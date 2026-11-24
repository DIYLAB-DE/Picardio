#ifndef PICARDIO_RADIO_SERVICE_H
#define PICARDIO_RADIO_SERVICE_H

#include <atomic>
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "VolumeService.h"

class SdService;
class StationService;
struct LanguageSnapshot;

/** @brief Konsistentes Abbild des Radioworkers, ohne Zugriff auf den Decoder. */
struct RadioSnapshot
{
    enum class State : uint8_t { Starting, Stopped, Changing, WaitingWifi, Connecting, Buffering, Playing, Error, Unavailable, Paused, Finished };
    enum class Source : uint8_t { Radio, File, Greeting };
    State state = State::Starting;
    Source source = Source::Radio;
    uint32_t generation = 0;
    uint32_t pcmFrames = 0;
    uint32_t pcmAgeMs = UINT32_MAX;
    uint32_t nonzeroBlocks = 0;
    uint32_t sampleRate = 0;
    uint32_t bitRate = 0;
    uint8_t volume = VolumeService::DEFAULT_VOLUME;
    uint16_t peakLeft = 0;
    uint16_t peakRight = 0;
    uint32_t stationIdentity = 0;
    int stationIndex = -1;
    int playingStationIndex = -1;
    char stationName[24] = {};
    char stationUrl[256] = {};
    char title[160] = {};
    char artist[96] = {};
    char filePath[256] = {};
    uint32_t mediaGeneration = 0;
    uint32_t elapsed = 0, duration = 0;
};

/** @brief Einziger Besitzer der öffentlichen Audio-API. Der Decoder betreibt seinen eigenen Ausgabetask. */
class RadioService
{
public:
    enum class Command : uint8_t { Stop, Quieter, Louder, Pause };

    /** @brief Startet Audio/I2S ohne automatische Wiedergabe. */
    bool begin(SdService &sd);
    /** @brief Fordert einmal pro Boot die Begrüßung nach geladener Sprache an. Bedienbefehle und ausstehende Ordnerstarts haben Vorrang, kein Dateizugriff. Aufruf aus der Hauptschleife. */
    void greetOnce(const LanguageSnapshot &language, bool folderStartPending);
    /** @brief Kopiert URL und Senderkennung in den Befehlsweg, ohne Netzwerkzugriff. Aufruf aus der Hauptschleife. */
    bool start(const char *url, uint32_t stationIdentity, const char *name);
    /** @brief Bindet die RAM-Auflösung stabiler Senderkennungen vor dem ersten Start. */
    void setStations(StationService &stations) { m_stations = &stations; }
    /** @brief Fordert eine lokale Datei der angegebenen Kartengeneration ohne Dateizugriff an. */
    bool startFile(const char *path, uint32_t mediaGeneration);
    /** @brief Übergibt Bedienaktionen ohne Netzwerk- oder Decoderzugriff. Neue Start-/Stoppbefehle überholen ältere. @note Aufruf aus der Hauptschleife, auch für USB und Webbefehle. */
    bool request(Command command);
    /** @brief Meldet einen Tastenton ohne Quellenwechsel. Kein Decoder-, Datei- oder I2S-Zugriff im Bedienpfad. */
    void requestKeyTone() { if (m_volume.ready() && m_volume.value()) m_keyToneRequested.store(true); }
    /** @brief Kopiert den letzten Status, veraltete Quellzustände werden als Wechsel gekennzeichnet. */
    RadioSnapshot snapshot() const;
    /** @brief Zählt PCM im Decoder-Ausgabetask ohne Allokation, Wartezeit oder Logausgabe. */
    void processPcm(const int32_t *samples, int16_t frames, bool *continueI2S);

private:
    struct SourceCommand
    {
        uint32_t generation;
        bool start;
        RadioSnapshot::Source source = RadioSnapshot::Source::Radio;
        uint32_t mediaGeneration = 0;
        uint32_t stationIdentity = 0;
        char url[256] = {};
        char name[24] = {};
    };
    static void task(void *context);
    void run();
    QueueHandle_t m_requests = nullptr;
    QueueHandle_t m_status = nullptr;
    QueueHandle_t m_pause = nullptr;
    SdService *m_sd = nullptr;
    StationService *m_stations = nullptr;
    bool m_greetingPending = true;
    std::atomic<bool> m_keyToneRequested{false};
    std::atomic<uint32_t> m_generation{0};
    std::atomic<RadioSnapshot::Source> m_requestedSource{RadioSnapshot::Source::Radio};
    std::atomic<uint32_t> m_activeGeneration{0};
    std::atomic<uint32_t> m_pcmFrames{0};
    std::atomic<uint32_t> m_lastPcm{0};
    std::atomic<uint32_t> m_nonzeroBlocks{0};
    std::atomic<uint32_t> m_peakPair{0};
    VolumeService m_volume;
    std::atomic<bool> m_outputAllowed{false};
};

#endif
