#include "RadioService.h"

#include <Arduino.h>
#include <Audio.h>
#include <WiFi.h>
#include <esp_spiffs.h>
#include <freertos/task.h>
#include <memory>
#include <new>
#include <cstring>

#include "BoardPins.h"
#include "StringUtils.h"
#include "AudioPeaks.h"
#include "SdService.h"
#include "LanguageService.h"
#include "LcarsKeyTone.h"
#include <cstdio>
#include <strings.h>

namespace
{
    constexpr uint32_t PCM_TIMEOUT_MS = 15000;
    constexpr uint32_t WIFI_TIMEOUT_MS = 30000;
    constexpr size_t MAX_TRACK_DIGITS = 3; ///< Längste Track- oder CD-Nummer am Anfang eines Dateinamens
    RadioService *pcmOwner = nullptr;

    /** @brief Erkennt UTF-16-Text, den der Decoder ohne Wandlung weitergegeben hat. Er beginnt mit der Byte-Reihenfolge-Markierung, roh als FF FE oder FE FF oder nach Latin-1-Wandlung als „ÿþ“ oder „þÿ“. Vom Text selbst steht höchstens das erste Zeichen da, weil die Kopie am ersten Nullbyte endet. Betroffen sind zum Beispiel Textframes in ID3v2.2-Tags, deren Kodierbyte der Decoder nicht auswertet. */
    bool unconvertedUtf16(const char *value)
    {
        const auto *bytes = reinterpret_cast<const unsigned char *>(value);
        if (bytes[0] == 0xFF) return bytes[1] == 0xFE;
        if (bytes[0] == 0xFE) return bytes[1] == 0xFF;
        // „ÿ“ ist C3 BF, „þ“ ist C3 BE. Jedes Byte wird erst gelesen, wenn das vorige kein Nullbyte war.
        return bytes[0] == 0xC3 && (bytes[1] == 0xBF || bytes[1] == 0xBE) && bytes[2] == 0xC3 && bytes[3] == (bytes[1] == 0xBF ? 0xBE : 0xBF);
    }

    /** @brief Anzahl der Ziffern am Textanfang, höchstens MAX_TRACK_DIGITS. */
    size_t trackDigits(const char *text)
    {
        size_t count = 0;
        while (count < MAX_TRACK_DIGITS && text[count] >= '0' && text[count] <= '9') ++count;
        return count;
    }

    /** @brief Ersatztitel aus dem Dateinamen ohne Ordner, Endung und führende Tracknummer wie „03 “, „03 - “, „03. “ oder „2-03 “ mit CD-Nummer. Ohne Trenner hinter der Nummer oder ohne übrigen Namen bleibt der Name bis auf die Endung erhalten. */
    void titleFromPath(const char *path, char (&title)[sizeof(RadioSnapshot::title)])
    {
        const char *slash = strrchr(path, '/');
        const char *name = slash ? slash + 1 : path;
        const char *end = strrchr(name, '.');
        if (!end || end == name) end = name + strlen(name);
        const size_t digits = trackDigits(name);
        const char *number = name + digits;
        if (digits && (*number == '-' || *number == '.' || *number == '_') && trackDigits(number + 1)) number += 1 + trackDigits(number + 1);
        const char *text = number;
        while (*text == ' ' || *text == '-' || *text == '.' || *text == '_') ++text;
        const char *start = digits && text > number && text < end ? text : name;
        stringutils::safeCopyUtf8(title, start);
        const size_t length = static_cast<size_t>(end - start);
        if (length < strlen(title)) title[length] = '\0';
    }
}

void audio_visualizer_process_i2s(int32_t *samples, int16_t frames, bool *continueI2S)
{
    if (pcmOwner)
        pcmOwner->processPcm(samples, frames, continueI2S);
    else if (continueI2S)
        *continueI2S = false;
}

bool RadioService::begin(SdService &sd)
{
    if (m_requests || m_status)
        return false;
    m_sd = &sd;
    m_volume.begin();
    m_requests = xQueueCreate(1, sizeof(SourceCommand));
    m_pause = xQueueCreate(1, sizeof(uint32_t));
    m_status = xQueueCreate(1, sizeof(RadioSnapshot));
    if (m_requests && m_status && m_pause && xTaskCreatePinnedToCore(task, "picardio-radio", 12288, this, 2, nullptr, 0) == pdPASS)
        return true;
    if (m_requests)
        vQueueDelete(m_requests);
    if (m_status)
        vQueueDelete(m_status);
    if (m_pause) vQueueDelete(m_pause);
    m_requests = m_status = m_pause = nullptr;
    return false;
}

void RadioService::greetOnce(const LanguageSnapshot &language, bool folderStartPending)
{
    if (!m_greetingPending) return;
    if (m_generation.load() != 0 || folderStartPending)
    {
        m_greetingPending = false;
        return;
    }
    if (language.state == LanguageSnapshot::State::Loading || !m_volume.ready()) return;
    m_greetingPending = false;
    if (language.state != LanguageSnapshot::State::Ready || !m_requests ||
        snapshot().state == RadioSnapshot::State::Unavailable)
    {
        Serial.println("STARTSOUND übersprungen: Sprache oder Audiodienst nicht bereit.");
        return;
    }
    SourceCommand source{};
    source.start = true;
    source.source = RadioSnapshot::Source::Greeting;
    stringutils::safeCopy(source.url, sizeof(source.url), language.language == Language::English ?
                          "/startsound/startsound-en.mp3" : "/startsound/startsound-de.mp3");
    m_requestedSource.store(source.source);
    source.generation = m_generation.fetch_add(1) + 1;
    xQueueOverwrite(m_requests, &source);
}

bool RadioService::start(const char *url, uint32_t stationIdentity, const char *name)
{
    if (!url || !name || !m_requests || snapshot().state == RadioSnapshot::State::Unavailable ||
        strnlen(url, sizeof(SourceCommand::url)) >= sizeof(SourceCommand::url) ||
        !((!strncmp(url, "http://", 7) && url[7]) || (!strncmp(url, "https://", 8) && url[8])))
        return false;
    SourceCommand source{};
    source.start = true;
    source.stationIdentity = stationIdentity;
    stringutils::safeCopy(source.url, sizeof(source.url), url);
    stringutils::safeCopyUtf8(source.name, name);
    m_requestedSource.store(RadioSnapshot::Source::Radio);
    m_outputAllowed.store(false);
    source.generation = m_generation.fetch_add(1) + 1;
    m_sd->cancelCover();
    return xQueueOverwrite(m_requests, &source) == pdPASS;
}

bool RadioService::startFile(const char *path, uint32_t mediaGeneration)
{
    if (!m_requests || snapshot().state == RadioSnapshot::State::Unavailable || !m_sd->mediaValid(mediaGeneration) ||
        !SdDirectory::validPath(path) || !SdDirectory::supportedName(path)) return false;
    SourceCommand source{};
    source.start = true;
    source.source = RadioSnapshot::Source::File;
    source.mediaGeneration = mediaGeneration;
    stringutils::safeCopyUtf8(source.url, path);
    m_requestedSource.store(RadioSnapshot::Source::File);
    m_outputAllowed.store(false);
    source.generation = m_generation.fetch_add(1) + 1;
    m_sd->cancelCover();
    return xQueueOverwrite(m_requests, &source) == pdPASS;
}

bool RadioService::request(Command command)
{
    if (!m_requests || snapshot().state == RadioSnapshot::State::Unavailable)
        return false;
    if (command == Command::Quieter || command == Command::Louder)
    {
        return m_volume.adjust(command == Command::Quieter ? -5 : 5);
    }
    if (command == Command::Pause)
    {
        const auto sound = snapshot();
        if (sound.source != RadioSnapshot::Source::File ||
            (sound.state != RadioSnapshot::State::Playing && sound.state != RadioSnapshot::State::Paused)) return false;
        return xQueueOverwrite(m_pause, &sound.generation) == pdPASS;
    }
    if (command != Command::Stop)
        return false;
    m_outputAllowed.store(false);
    SourceCommand source{m_generation.fetch_add(1) + 1, false};
    source.source = m_requestedSource.load();
    if (source.source == RadioSnapshot::Source::Greeting)
    {
        source.source = RadioSnapshot::Source::Radio;
        m_requestedSource.store(source.source);
    }
    m_sd->cancelCover();
    return xQueueOverwrite(m_requests, &source) == pdPASS;
}

void RadioService::processPcm(const int32_t *samples, int16_t frames, bool *continueI2S)
{
    const bool allowed = m_outputAllowed.load() && m_activeGeneration.load() == m_generation.load();
    if (continueI2S)
        *continueI2S = allowed;
    if (!allowed || !samples || frames <= 0)
        return;
    m_pcmFrames.fetch_add(static_cast<uint32_t>(frames));
    m_lastPcm.store(millis());
    const auto peaks = AudioPeaks::capture(samples, frames);
    if (peaks.signal) m_nonzeroBlocks.fetch_add(1);
    uint32_t previous = m_peakPair.load();
    uint32_t next;
    do
    {
        next = AudioPeaks::merge(previous, peaks.packed);
    } while (!m_peakPair.compare_exchange_weak(previous, next));
}

void RadioService::task(void *context)
{
    static_cast<RadioService *>(context)->run();
    vTaskDelete(nullptr);
}

void RadioService::run()
{
    RadioSnapshot status;
    LcarsKeyTone keyTone(m_keyToneRequested);
    std::unique_ptr<Audio> decoder(new (std::nothrow) Audio);
    if (!decoder)
    {
        status.state = RadioSnapshot::State::Unavailable;
        xQueueOverwrite(m_status, &status);
        return;
    }
    Audio &audio = *decoder;
    bool acceptEvents = false, eof = false;
    pcmOwner = this;
    Audio::audio_info_callback = [&](Audio::msg_t message)
    {
        // Logereignisse können aus dem Ausgabetask stammen. Nur der Host-Callback verändert Metadaten.
        if (message.e == Audio::evt_log || !acceptEvents || status.generation != m_generation.load())
            return;
        if (message.e == Audio::evt_streamtitle)
        {
            stringutils::safeCopyUtf8(status.title, message.msg);
            Serial.printf("RADIO title=%s\n", status.title);
        }
        else if (message.e == Audio::evt_eof && status.source != RadioSnapshot::Source::Radio)
            eof = true;
        else if (message.e == Audio::evt_image && status.source == RadioSnapshot::Source::File)
        {
            SdCoverRequest cover;
            cover.playback = status.generation;
            cover.media = status.mediaGeneration;
            stringutils::safeCopyUtf8(cover.path, status.filePath);
            cover.invalidEmbedded = message.vec.size() > 16 || message.vec.size() % 2;
            if (!cover.invalidEmbedded && message.vec.size() >= 2)
            {
                cover.offset = message.vec[0];
                cover.length = message.vec[1];
            }
            m_sd->requestCover(cover);
        }
        else if (message.e == Audio::evt_id3data && status.source == RadioSnapshot::Source::File && message.msg)
        {
            // Der Decoder benennt ID3- und Vorbis-Felder ausdrücklich. Keine Zerlegung freier Titeltexte.
            constexpr const char *titleKeys[] = {"Title: ", "TITLE=", "Title/Songname/Content description: "};
            constexpr const char *artistKeys[] = {"Artist: ", "ARTIST=", "Lead artist(s)/Lead performer(s)/Soloist(s)/Performing group: "};
            for (const char *key : titleKeys)
            {
                if (strncasecmp(message.msg, key, strlen(key))) continue;
                const char *value = message.msg + strlen(key);
                if (!unconvertedUtf16(value)) stringutils::safeCopyUtf8(status.title, value);
                else
                {
                    // Ein früher gelieferter lesbarer Titel bleibt stehen.
                    if (!status.title[0]) titleFromPath(status.filePath, status.title);
                    Serial.printf("ID3 Titel verworfen, UTF-16 ohne Wandlung. Anzeige: %s\n", status.title);
                }
            }
            for (const char *key : artistKeys)
            {
                if (strncasecmp(message.msg, key, strlen(key))) continue;
                const char *value = message.msg + strlen(key);
                if (!unconvertedUtf16(value)) stringutils::safeCopyUtf8(status.artist, value);
                else Serial.println("ID3 Interpret verworfen, UTF-16 ohne Wandlung.");
            }
            for (char *field : {status.title, status.artist})
            {
                for (char *p = field; *p; ++p)
                    if (static_cast<uint8_t>(*p) < 32 || *p == 127) *p = ' ';
                size_t length = strlen(field);
                while (length && field[length - 1] == ' ') field[--length] = '\0';
            }
        }
        else if (message.e == Audio::evt_info && message.msg)
            Serial.printf("DECODER %s\n", message.msg);
    };
    audio.setVolumeSteps(100);
    while (!m_volume.ready()) vTaskDelay(pdMS_TO_TICKS(2));
    status.volume = m_volume.value();
    audio.setVolume(status.volume, 1);
    audio.forceMono(false);
    audio.setConnectionTimeout(2000, 5000);
    audio.settings.DMA_DESC_NUM = 20;
    audio.settings.DMA_FRAME_NUM = 256;
    if (!audio.setOutputEffect(keyTone)) Serial.println("AUDIO Tastenton nicht verfügbar: Mischpuffer fehlt.");
    if (!audio.setPinout(BoardPins::AUDIO_BCLK, BoardPins::AUDIO_WS, BoardPins::AUDIO_DOUT))
    {
        status.state = RadioSnapshot::State::Unavailable;
        xQueueOverwrite(m_status, &status);
        Audio::audio_info_callback = nullptr;
        pcmOwner = nullptr;
        return;
    }
    status.state = RadioSnapshot::State::Stopped;
    bool active = false;
    bool waiting = false, paused = false, fileLease = false, flashMounted = false;
    char streamUrl[256] = {};
    uint32_t started = 0;
    uint32_t lastPublish = 0;
    const auto closeSource = [&]()
    {
        m_outputAllowed.store(false);
        acceptEvents = false;
        if (fileLease) m_sd->lockIo();
        // stopSong() schließt die Datei auch aus der Pause und wartet dabei auf einen laufenden Block der Lese-Task des Decoders. Karte und SPIFFS werden erst danach freigegeben.
        audio.stopSong();
        audio.loop();
        if (fileLease)
        {
            m_sd->unlockIo();
            m_sd->releaseFile();
            fileLease = false;
        }
        if (flashMounted)
        {
            esp_vfs_spiffs_unregister("spiffs");
            flashMounted = false;
        }
        active = waiting = paused = eof = false;
    };
    const auto greetingDone = [&]()
    {
        const uint32_t generation = status.generation;
        status = RadioSnapshot{};
        status.generation = generation;
        status.state = RadioSnapshot::State::Stopped;
        status.volume = m_volume.value();
        m_pcmFrames.store(0);
        m_lastPcm.store(0);
        m_nonzeroBlocks.store(0);
        m_peakPair.store(0);
    };
    xQueueOverwrite(m_status, &status);
    for (;;)
    {
        bool changed = false;
        SourceCommand command;
        if (xQueueReceive(m_requests, &command, 0) == pdPASS)
        {
            closeSource();
            waiting = command.start;
            m_pcmFrames.store(0);
            m_lastPcm.store(0);
            m_nonzeroBlocks.store(0);
            m_peakPair.store(0);
            m_activeGeneration.store(command.generation);
            status = RadioSnapshot{};
            status.volume = m_volume.value();
            audio.setVolume(status.volume, 1);
            status.generation = command.generation;
            status.source = command.source;
            status.mediaGeneration = command.mediaGeneration;
            if (command.source == RadioSnapshot::Source::File) stringutils::safeCopyUtf8(status.filePath, command.url);
            status.stationIdentity = command.stationIdentity;
            stringutils::safeCopy(status.stationUrl, sizeof(status.stationUrl), command.source == RadioSnapshot::Source::Radio ? command.url : "");
            stringutils::safeCopyUtf8(status.stationName, command.name);
            stringutils::safeCopy(streamUrl, sizeof(streamUrl), command.url);
            status.state = !waiting ? RadioSnapshot::State::Stopped : command.source != RadioSnapshot::Source::Radio ? RadioSnapshot::State::Connecting : RadioSnapshot::State::WaitingWifi;
            started = millis();
            changed = true;
        }
        const uint8_t volume = m_volume.value();
        if (volume != status.volume)
        {
            audio.setVolume(volume, 1);
            status.volume = volume;
            changed = true;
        }
        if (waiting && status.generation == m_generation.load())
        {
            if (status.source != RadioSnapshot::Source::Radio || WiFi.status() == WL_CONNECTED)
            {
                waiting = false;
                status.state = RadioSnapshot::State::Connecting;
                xQueueOverwrite(m_status, &status);
                acceptEvents = true;
                if (status.source == RadioSnapshot::Source::File)
                {
                    SdCoverRequest cover;
                    cover.playback = status.generation;
                    cover.media = status.mediaGeneration;
                    stringutils::safeCopyUtf8(cover.path, status.filePath);
                    m_sd->requestCover(cover);
                    fileLease = m_sd->acquireFile(status.mediaGeneration);
                    if (fileLease)
                    {
                        char path[272];
                        std::snprintf(path, sizeof(path), "/sdcard%s", streamUrl);
                        m_sd->lockIo();
                        active = audio.connecttoFS(path);
                        m_sd->unlockIo();
                    }
                }
                else if (status.source == RadioSnapshot::Source::Greeting)
                {
                    const esp_vfs_spiffs_conf_t config = {"/startsound", "spiffs", 1, false};
                    const esp_err_t result = esp_vfs_spiffs_register(&config);
                    flashMounted = result == ESP_OK;
                    if (flashMounted) active = audio.connecttoFS(streamUrl);
                    Serial.printf("STARTSOUND mount=%d start=%u path=%s\n", static_cast<int>(result), active, streamUrl);
                }
                else active = audio.connecttohost(streamUrl);
                started = millis();
                // Ein während DNS/TCP eingetroffener Stopp darf keinen alten Start hörbar machen.
                if (status.generation != m_generation.load())
                {
                    closeSource();
                    continue;
                }
                if (!active) closeSource();
                m_outputAllowed.store(active);
                status.state = active ? RadioSnapshot::State::Buffering : RadioSnapshot::State::Error;
                if (!active && status.source == RadioSnapshot::Source::Greeting) greetingDone();
                changed = true;
            }
            else if (millis() - started >= WIFI_TIMEOUT_MS)
            {
                waiting = false;
                status.state = RadioSnapshot::State::Error;
                changed = true;
            }
        }
        uint32_t pauseGeneration;
        if (xQueueReceive(m_pause, &pauseGeneration, 0) == pdPASS && active && fileLease &&
            pauseGeneration == status.generation && pauseGeneration == m_generation.load())
        {
            m_outputAllowed.store(false);
            if (audio.pauseResume()) paused = !paused;
            if (!paused)
            {
                m_lastPcm.store(0);
                started = millis();
                m_outputAllowed.store(true);
            }
            changed = true;
        }
        if (fileLease) m_sd->lockIo();
        audio.loop();
        // Ein EOF-Ereignis kann erst beim nächsten loop() aus der Ereignisqueue kommen.
        if (active && status.source != RadioSnapshot::Source::Radio && !paused && !audio.isRunning()) audio.loop();
        if (fileLease) m_sd->unlockIo();
        if (active)
        {
            const uint32_t lastPcm = m_lastPcm.load();
            const uint32_t now = millis();
            const auto previous = status.state;
            const bool file = status.source == RadioSnapshot::Source::File;
            const bool greeting = status.source == RadioSnapshot::Source::Greeting;
            const bool mediaLost = file && !m_sd->mediaValid(status.mediaGeneration);
            const bool ended = !paused && !audio.isRunning();
            const bool timedOut = !paused && static_cast<int32_t>(now - (lastPcm ? lastPcm : started)) > static_cast<int32_t>(PCM_TIMEOUT_MS);
            if (mediaLost || ended || timedOut || (status.source == RadioSnapshot::Source::Radio && WiFi.status() != WL_CONNECTED))
            {
                const bool finished = (file || greeting) && eof && !mediaLost && !timedOut && m_pcmFrames.load() > 0;
                closeSource();
                status.state = finished ? RadioSnapshot::State::Finished : RadioSnapshot::State::Error;
                if (finished && status.duration) status.elapsed = status.duration;
                Serial.printf("AUDIO END source=%s finished=%u mediaLost=%u\n", greeting ? "STARTSOUND" : file ? "FILE" : "RADIO", finished, mediaLost);
                if (greeting) greetingDone();
            }
            else
            {
                status.state = paused ? RadioSnapshot::State::Paused : lastPcm && now - lastPcm < 1500 ? RadioSnapshot::State::Playing : RadioSnapshot::State::Buffering;
                status.sampleRate = audio.getSampleRate();
                status.bitRate = audio.getBitRate();
                if (file)
                {
                    status.elapsed = audio.getAudioCurrentTime();
                    status.duration = audio.getAudioFileDuration();
                }
            }
            changed |= previous != status.state;
        }
        if (changed || millis() - lastPublish >= 100)
        {
            lastPublish = millis();
            status.pcmFrames = m_pcmFrames.load();
            status.nonzeroBlocks = m_nonzeroBlocks.load();
            const uint32_t lastPcm = m_lastPcm.load();
            status.pcmAgeMs = lastPcm ? millis() - lastPcm : UINT32_MAX;
            const uint32_t peaks = m_peakPair.exchange(0);
            const bool showPeaks = status.state == RadioSnapshot::State::Playing && status.volume > 0;
            status.peakLeft = showPeaks ? static_cast<uint16_t>(peaks) : 0;
            status.peakRight = showPeaks ? static_cast<uint16_t>(peaks >> 16) : 0;
            xQueueOverwrite(m_status, &status);
        }
        vTaskDelay(pdMS_TO_TICKS(2));
    }
}
