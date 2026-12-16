#include "SdService.h"

#include <Arduino.h>
#include <SD_MMC.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <strings.h>
#include <freertos/task.h>

#include "BoardPins.h"
#include "SdCardWatch.h"
#include "SdCoverService.h"
#include "StringUtils.h"
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <cstdlib>
#include <utility>
#include <new>

namespace
{
    constexpr char MOUNT_POINT[] = "/sdcard";
    constexpr uint32_t MAX_ROOT_ENTRIES = 256;
    constexpr uint32_t MAX_SAMPLE_ENTRIES = 256;
    constexpr unsigned MAX_SAMPLE_DEPTH = 4;
    constexpr size_t SAMPLE_BYTES = 512;
    constexpr unsigned RANDOM_ATTEMPTS = 12; ///< Neuanfänge der Zufallssuche in der Wurzel nach leeren Ordnern oder zu tiefen Wegen
    constexpr unsigned RANDOM_DEPTH = 20;    ///< Tiefste Ordnerebene unter der Wurzel, die die Zufallssuche betritt

    /** @brief Kartenzugriff eines Ordnerlesens im SD-Worker. Ein neuerer Auftrag derselben Art oder eine andere Karte bricht ab. */
    class ScanAccess final : public SdDirectory::Access
    {
    public:
        ScanAccess(SdService &service, const std::atomic<uint32_t> &current, uint32_t id, uint32_t generation)
            : m_service(service), m_current(current), m_id(id), m_generation(generation) {}
        void lock() override { m_service.lockIo(); }
        void unlock() override { m_service.unlockIo(); vTaskDelay(pdMS_TO_TICKS(1)); }
        bool cancelled() override { return m_current.load() != m_id || !m_service.mediaValid(m_generation); }
    private:
        SdService &m_service;
        const std::atomic<uint32_t> &m_current;
        uint32_t m_id, m_generation;
    };

    bool sampleFile(const char *path, off_t size, uint32_t &sampleBytes)
    {
        FILE *file = std::fopen(path, "rb");
        if (!file)
            return false;
        uint8_t buffer[SAMPLE_BYTES];
        const size_t expected = size < static_cast<off_t>(sizeof(buffer)) ? static_cast<size_t>(size) : sizeof(buffer);
        const size_t count = std::fread(buffer, 1, expected, file);
        const bool ok = count == expected && !std::ferror(file);
        std::fclose(file);
        if (ok)
        {
            sampleBytes = count;
            Serial.printf("SD sample bytes=%u path=%s\n", static_cast<unsigned>(count), path);
        }
        return ok;
    }
}

bool SdService::begin()
{
    if (m_requests || m_status)
        return false;
    m_requests = xQueueCreate(1, sizeof(bool));
    m_status = xQueueCreate(1, sizeof(SdSnapshot));
    m_browseRequests = xQueueCreate(1, sizeof(BrowseRequest));
    m_browserStatus = xQueueCreate(1, sizeof(SdBrowserSnapshot));
    m_randomRequests = xQueueCreate(1, sizeof(RandomRequest));
    m_randomStatus = xQueueCreate(1, sizeof(SdRandomSnapshot));
    m_ioMutex = xSemaphoreCreateMutex();
    m_browserMutex = xSemaphoreCreateMutex();
    m_entries = static_cast<SdFileEntry *>(heap_caps_calloc(SdDirectory::MAX_ENTRIES, sizeof(SdFileEntry), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_work = static_cast<SdFileEntry *>(heap_caps_calloc(SdDirectory::MAX_ENTRIES, sizeof(SdFileEntry), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_cover = new (std::nothrow) SdCoverService(*this);
    if (m_cover && !m_cover->begin()) { delete m_cover; m_cover = nullptr; }
    Serial.printf("SD COVER service=%u\n", m_cover != nullptr);
    m_upload = new (std::nothrow) SdUploadService(*this);
    if (m_upload && !m_upload->begin()) { delete m_upload; m_upload = nullptr; }
    Serial.printf("SD UPLOAD service=%u\n", m_upload != nullptr);
    if (m_requests && m_status && m_browseRequests && m_browserStatus && m_randomRequests && m_randomStatus && m_ioMutex && m_browserMutex && m_entries && m_work && xTaskCreatePinnedToCore(task, "picardio-sd", 8192, this, 1, nullptr, 0) == pdPASS)
        return true;
    if (m_requests)
        vQueueDelete(m_requests);
    if (m_status)
        vQueueDelete(m_status);
    if (m_browseRequests) vQueueDelete(m_browseRequests);
    if (m_browserStatus) vQueueDelete(m_browserStatus);
    if (m_randomRequests) vQueueDelete(m_randomRequests);
    if (m_randomStatus) vQueueDelete(m_randomStatus);
    if (m_ioMutex) vSemaphoreDelete(m_ioMutex);
    if (m_browserMutex) vSemaphoreDelete(m_browserMutex);
    free(m_entries); free(m_work);
    delete m_cover;
    delete m_upload;
    m_upload = nullptr;
    m_cover = nullptr;
    m_entries = m_work = nullptr;
    m_ioMutex = m_browserMutex = nullptr;
    m_requests = m_status = m_browseRequests = m_browserStatus = m_randomRequests = m_randomStatus = nullptr;
    return false;
}

bool SdService::check()
{
    const bool requested = true;
    return m_requests && snapshot().state != SdSnapshot::State::Error && xQueueOverwrite(m_requests, &requested) == pdPASS;
}

SdSnapshot SdService::snapshot() const
{
    SdSnapshot result;
    if (!m_status)
        result.state = SdSnapshot::State::Error;
    else
        xQueuePeek(m_status, &result, 0);
    return result;
}

void SdService::task(void *context)
{
    static_cast<SdService *>(context)->run();
    vTaskDelete(nullptr);
}

bool SdService::inspectRoot(SdSnapshot &status)
{
    DIR *directory = opendir(MOUNT_POINT);
    if (!directory)
        return false;
    bool ok = true;
    uint32_t entries = 0;
    while (ok)
    {
        errno = 0;
        const auto *entry = readdir(directory);
        if (!entry)
        {
            ok = errno == 0;
            break;
        }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        if (entries == MAX_ROOT_ENTRIES)
        {
            status.rootLimited = true;
            break;
        }
        ++entries;
        char path[sizeof(entry->d_name) + sizeof(MOUNT_POINT) + 1];
        const int length = std::snprintf(path, sizeof(path), "%s/%s", MOUNT_POINT, entry->d_name);
        struct stat info = {};
        if (length < 0 || static_cast<size_t>(length) >= sizeof(path) || stat(path, &info))
        {
            ok = false;
            break;
        }
        if (S_ISDIR(info.st_mode))
            ++status.rootDirectories;
        else if (S_ISREG(info.st_mode))
            ++status.rootFiles;
        if (entries <= 8)
            Serial.printf("SD entry kind=%s name=%s\n", S_ISDIR(info.st_mode) ? "dir" : "file", entry->d_name);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    closedir(directory);
    return ok;
}

bool SdService::findSample(SdSnapshot &status, const char *path, unsigned depth, uint32_t &entries)
{
    DIR *directory = opendir(path);
    if (!directory)
        return false;
    bool ok = true;
    while (ok && !status.sampleBytes)
    {
        errno = 0;
        const auto *entry = readdir(directory);
        if (!entry)
        {
            ok = errno == 0;
            break;
        }
        if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, ".."))
            continue;
        if (entries == MAX_SAMPLE_ENTRIES)
        {
            status.sampleLimited = true;
            break;
        }
        ++entries;
        // Die Leseprobe soll eine Nutzdatei treffen, keine Verwaltungsdaten des Kartenlesers.
        if (entry->d_name[0] == '.' || !strcasecmp(entry->d_name, "System Volume Information") || !strcasecmp(entry->d_name, "$RECYCLE.BIN"))
            continue;
        char child[512];
        const int length = std::snprintf(child, sizeof(child), "%s/%s", path, entry->d_name);
        if (length < 0 || static_cast<size_t>(length) >= sizeof(child))
        {
            status.sampleLimited = true;
            continue;
        }
        struct stat info = {};
        if (stat(child, &info))
        {
            ok = false;
            break;
        }
        if (S_ISDIR(info.st_mode))
        {
            if (depth < MAX_SAMPLE_DEPTH)
                ok = findSample(status, child, depth + 1, entries);
            else
                status.sampleLimited = true;
        }
        else if (S_ISREG(info.st_mode) && info.st_size > 0)
            ok = sampleFile(child, info.st_size, status.sampleBytes);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    closedir(directory);
    if (status.sampleBytes)
        status.sampleLimited = false;
    return ok;
}

void SdService::run()
{
    SdSnapshot status;
    pinMode(BoardPins::SD_D3, OUTPUT);
    digitalWrite(BoardPins::SD_D3, HIGH);
    vTaskDelay(pdMS_TO_TICKS(10));
    if (!SD_MMC.setPins(BoardPins::SD_CLK, BoardPins::SD_CMD, BoardPins::SD_D0))
    {
        status.state = SdSnapshot::State::Error;
        xQueueOverwrite(m_status, &status);
        return;
    }
    SdCardWatch watch;
    watch.retry();
    alignas(4) uint8_t sector[SAMPLE_BYTES];
    for (;;)
    {
        bool requested;
        if (xQueueReceive(m_requests, &requested, 0) == pdPASS)
        {
            watch.retry();
            watch.failed();
        }
        const auto step = watch.poll(millis(), m_audioUsing.load());
        if (step == SdCardWatch::Step::Mount)
        {
            status = SdSnapshot{};
            status.generation = watch.generation();
            status.state = SdSnapshot::State::Checking;
            xQueueOverwrite(m_status, &status);
            // Aushängen und Mounten sind erst nach Freigabe aller Decoder-Dateien erlaubt.
            const bool mounted = SD_MMC.begin(MOUNT_POINT, true, false, BoardPins::SD_FREQUENCY_KHZ, 4);
            status.state = SdSnapshot::State::Unavailable;
            bool ok = false;
            if (mounted)
            {
                status.cardBytes = SD_MMC.cardSize();
                status.volumeBytes = SD_MMC.totalBytes();
                const bool readable = SD_MMC.sectorSize() == sizeof(sector) && SD_MMC.readRAW(sector, 0);
                uint32_t entries = 0;
                ok = readable && status.volumeBytes > 0 && inspectRoot(status) && findSample(status, MOUNT_POINT, 0, entries);
                status.state = ok ? SdSnapshot::State::Ready : SdSnapshot::State::ReadError;
                if (!ok) SD_MMC.end();
            }
            watch.mounted(ok, millis());
            m_generation.store(watch.generation());
            m_ready.store(ok);
            xQueueOverwrite(m_status, &status);
        }
        else if (step == SdCardWatch::Step::Probe)
        {
            lockIo();
            const bool answered = SD_MMC.readRAW(sector, 0);
            unlockIo();
            if (watch.probed(answered))
            {
                // Erst neue Nutzer sperren, danach darf poll() auf die Dateifreigabe warten.
                m_ready.store(false);
                m_generation.store(watch.generation());
                status.state = SdSnapshot::State::Unavailable;
                status.generation = watch.generation();
                m_requestId.fetch_add(1);
                Serial.printf("SD LOST generation=%lu\n", static_cast<unsigned long>(status.generation));
            }
            else if (answered) ++status.probes;
            xQueueOverwrite(m_status, &status);
        }
        else if (step == SdCardWatch::Step::Unmount)
        {
            SD_MMC.end();
            watch.unmounted();
            Serial.println("SD UNMOUNTED");
        }
        BrowseRequest request;
        if (xQueueReceive(m_browseRequests, &request, 0) == pdPASS && request.id == m_requestId.load() && mediaValid(request.generation))
        {
            const uint32_t started = millis();
            ScanAccess access(*this, m_requestId, request.id, request.generation);
            const auto result = SdDirectory::scan(MOUNT_POINT, request.path, m_work, access);
            if (!access.cancelled())
            {
                xSemaphoreTake(m_browserMutex, portMAX_DELAY);
                std::swap(m_entries, m_work);
                m_cacheId = request.id;
                m_cacheCount = result.count;
                xSemaphoreGive(m_browserMutex);
                SdBrowserSnapshot browser;
                browser.state = result.state;
                browser.requestId = request.id;
                browser.generation = request.generation;
                browser.count = result.count;
                browser.skipped = result.skipped;
                stringutils::safeCopyUtf8(browser.path, request.path);
                xQueueOverwrite(m_browserStatus, &browser);
                Serial.printf("SD BROWSER id=%lu generation=%lu state=%u count=%u skipped=%u ms=%lu path=%s\n", static_cast<unsigned long>(request.id), static_cast<unsigned long>(request.generation), static_cast<unsigned>(result.state), result.count, result.skipped, static_cast<unsigned long>(millis() - started), request.path);
                if (result.state == SdDirectory::State::Error) watch.failed();
            }
        }
        RandomRequest random;
        if (xQueueReceive(m_randomRequests, &random, 0) == pdPASS && random.id == m_randomId.load())
        {
            const uint32_t started = millis();
            SdRandomSnapshot result;
            result.requestId = random.id;
            result.generation = random.generation;
            result.state = mediaValid(random.generation) ? walkRandom(random, result.entry) : SdRandomSnapshot::State::Error;
            // Eine abgebrochene Suche bleibt unveröffentlicht, der Auftraggeber wartet auf seine neuere Kennung.
            if (result.state != SdRandomSnapshot::State::Searching && random.id == m_randomId.load())
            {
                xQueueOverwrite(m_randomStatus, &result);
                Serial.printf("SD RANDOM id=%lu state=%u ms=%lu stack=%u path=%s\n", static_cast<unsigned long>(random.id), static_cast<unsigned>(result.state), static_cast<unsigned long>(millis() - started), static_cast<unsigned>(uxTaskGetStackHighWaterMark(nullptr)), result.state == SdRandomSnapshot::State::Found ? result.entry.path : "");
            }
            if (result.state == SdRandomSnapshot::State::Error && mediaValid(random.generation)) watch.failed();
        }
        if (m_upload)
        {
            char changedFolder[256];
            uint32_t changedMedia = 0;
            if (m_upload->process(changedFolder, changedMedia) && m_cover) m_cover->uploaded(changedFolder, changedMedia);
        }
        if (m_cover) m_cover->process();
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

SdRandomSnapshot::State SdService::walkRandom(const RandomRequest &request, SdFileEntry &out)
{
    ScanAccess access(*this, m_randomId, request.id, request.generation);
    char path[256];
    for (unsigned attempt = 0; attempt < RANDOM_ATTEMPTS; ++attempt)
    {
        stringutils::safeCopyUtf8(path, "/");
        // Jeder Eintrag eines Ordners hat dieselbe Chance, ein Ordner führt eine Ebene tiefer. Ein leerer Ordner beginnt den Weg neu.
        for (unsigned depth = 0;; ++depth)
        {
            const auto result = SdDirectory::scan(MOUNT_POINT, path, m_work, access);
            if (result.state == SdDirectory::State::Cancelled || access.cancelled()) return SdRandomSnapshot::State::Searching;
            if (result.state == SdDirectory::State::Error) return SdRandomSnapshot::State::Error;
            if (!result.count) break;
            const SdFileEntry &entry = m_work[esp_random() % result.count];
            if (!entry.directory)
            {
                out = entry;
                return SdRandomSnapshot::State::Found;
            }
            if (depth == RANDOM_DEPTH) break;
            stringutils::safeCopyUtf8(path, entry.path);
        }
    }
    return SdRandomSnapshot::State::NotFound;
}

bool SdService::mediaValid(uint32_t generation) const
{
    return m_ready.load() && m_generation.load() == generation;
}

bool SdService::requestCover(const SdCoverRequest &request) { return m_cover && m_cover->request(request); }
void SdService::cancelCover() { if (m_cover) m_cover->cancel(); }
SdCoverFrame SdService::cover() const { return m_cover ? m_cover->frame() : SdCoverFrame{}; }
bool SdService::copyCover(uint32_t id, uint32_t revision, uint16_t *out) const { return m_cover && m_cover->copyPixels(id, revision, out); }
bool SdService::copyWebCover(uint32_t id, uint32_t revision, uint16_t *out) const { return m_cover && m_cover->copyWebPixels(id, revision, out); }

bool SdService::acquireFile(uint32_t generation)
{
    bool idle = false;
    if (!m_audioUsing.compare_exchange_strong(idle, true)) return false;
    // Das Nutzungsrecht steht vor der Gültigkeitsprüfung. Bei Kartenverlust wird vor dem Aushängen gesperrt.
    if (mediaValid(generation)) return true;
    m_audioUsing.store(false);
    return false;
}

void SdService::releaseFile() { m_audioUsing.store(false); }
void SdService::lockIo() { if (m_ioMutex) xSemaphoreTake(m_ioMutex, portMAX_DELAY); }
void SdService::unlockIo() { if (m_ioMutex) xSemaphoreGive(m_ioMutex); }

uint32_t SdService::browse(const char *path)
{
    if (!m_browseRequests || !m_ready.load() || !SdDirectory::validPath(path)) return 0;
    BrowseRequest request{};
    request.id = m_requestId.fetch_add(1) + 1;
    if (!request.id) request.id = m_requestId.fetch_add(1) + 1;
    request.generation = m_generation.load();
    stringutils::safeCopyUtf8(request.path, path);
    SdBrowserSnapshot pending;
    pending.requestId = request.id;
    pending.generation = request.generation;
    stringutils::safeCopyUtf8(pending.path, path);
    xQueueOverwrite(m_browserStatus, &pending);
    return xQueueOverwrite(m_browseRequests, &request) == pdPASS ? request.id : 0;
}

uint32_t SdService::pickRandom()
{
    if (!m_randomRequests || !m_randomStatus || !m_ready.load()) return 0;
    RandomRequest request{};
    request.id = m_randomId.fetch_add(1) + 1;
    if (!request.id) request.id = m_randomId.fetch_add(1) + 1;
    request.generation = m_generation.load();
    SdRandomSnapshot pending;
    pending.state = SdRandomSnapshot::State::Searching;
    pending.requestId = request.id;
    pending.generation = request.generation;
    xQueueOverwrite(m_randomStatus, &pending);
    return xQueueOverwrite(m_randomRequests, &request) == pdPASS ? request.id : 0;
}

SdRandomSnapshot SdService::randomPick() const
{
    SdRandomSnapshot result;
    if (m_randomStatus) xQueuePeek(m_randomStatus, &result, 0);
    return result;
}

SdBrowserSnapshot SdService::browser() const
{
    SdBrowserSnapshot result;
    if (!m_browserStatus) result.state = SdDirectory::State::Error;
    else xQueuePeek(m_browserStatus, &result, 0);
    if (m_browserStatus && (result.requestId != m_requestId.load() || !mediaValid(result.generation)))
    {
        result.state = m_ready.load() ? SdDirectory::State::Loading : SdDirectory::State::Error;
        result.requestId = m_requestId.load();
        result.generation = m_generation.load();
        result.count = 0;
        result.skipped = 0;
    }
    return result;
}

bool SdService::entry(uint32_t requestId, size_t index, SdFileEntry &out) const
{
    if (!m_browserMutex || !m_ready.load() || requestId != m_requestId.load() || xSemaphoreTake(m_browserMutex, 0) != pdPASS) return false;
    const bool valid = requestId == m_cacheId && index < m_cacheCount;
    if (valid) out = m_entries[index];
    xSemaphoreGive(m_browserMutex);
    return valid;
}

bool SdService::copyTracks(uint32_t requestId, SdFileEntry *out, size_t capacity, size_t &count) const
{
    if (!out || !m_browserMutex || !m_ready.load() || requestId != m_requestId.load() || xSemaphoreTake(m_browserMutex, 0) != pdPASS) return false;
    const bool valid = requestId == m_cacheId;
    if (valid)
    {
        count = 0;
        for (size_t i = 0; i < m_cacheCount && count < capacity; ++i)
            if (!m_entries[i].directory) out[count++] = m_entries[i];
    }
    xSemaphoreGive(m_browserMutex);
    return valid;
}
