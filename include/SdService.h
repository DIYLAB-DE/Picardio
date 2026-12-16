#ifndef PICARDIO_SD_SERVICE_H
#define PICARDIO_SD_SERVICE_H

#include <cstdint>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include "SdDirectory.h"
#include "CoverImage.h"
#include "SdUploadService.h"

class SdCoverService;

/** @brief Kopierter Stand der lesenden SD-Hardwareprüfung, ohne offene Dateihandles. */
struct SdSnapshot
{
    enum class State : uint8_t { Starting, Checking, Ready, Unavailable, ReadError, Error };
    State state = State::Starting;
    uint64_t cardBytes = 0;
    uint64_t volumeBytes = 0;
    uint32_t rootFiles = 0;
    uint32_t rootDirectories = 0;
    uint32_t sampleBytes = 0;
    uint32_t probes = 0;
    bool rootLimited = false;
    bool sampleLimited = false;
    uint32_t generation = 1;
};

/** @brief Kopierter Browserstand. Einträge werden getrennt und nur für diese Kennung gelesen. */
struct SdBrowserSnapshot
{
    SdDirectory::State state = SdDirectory::State::Loading;
    uint32_t requestId = 0, generation = 0;
    uint16_t count = 0, skipped = 0;
    char path[256] = "/";
};

/** @brief Kopiertes Ergebnis einer Zufallssuche über die ganze Karte. Der Eintrag gilt nur im Zustand Found. */
struct SdRandomSnapshot
{
    enum class State : uint8_t { Idle, Searching, Found, NotFound, Error };
    State state = State::Idle;
    uint32_t requestId = 0, generation = 0;
    SdFileEntry entry;
};

/** @brief Kartenlebenszyklus und Browser im Worker, Dateiwiedergabe mit exklusivem Audio-Nutzungsrecht. */
class SdService
{
public:
    /** @brief Startet den Worker und die erste Kartenprüfung, ohne auf Karten-I/O zu warten. */
    bool begin();
    /** @brief Fordert erneutes Einbinden und Lesen an, mehrere wartende Aufträge werden zusammengefasst. */
    bool check();
    /** @brief Holt den letzten bestätigten Stand ohne Karten-I/O oder Wartezeit. */
    SdSnapshot snapshot() const;
    /** @brief Fordert einen Ordner an und liefert seine Kennung oder null. Kein I/O, ältere Aufträge werden entwertet. */
    uint32_t browse(const char *path);
    /** @brief Holt Browserstatus und Kennung, ausstehende Ergebnisse erscheinen als ladend. */
    SdBrowserSnapshot browser() const;
    /** @brief Kopiert einen bestätigten Eintrag ohne Warten oder Dateizugriff. */
    bool entry(uint32_t requestId, size_t index, SdFileEntry &out) const;
    /** @brief Kopiert bestätigte Audiodateien ohne Warten. false lässt Puffer und Anzahl unverändert. */
    bool copyTracks(uint32_t requestId, SdFileEntry *out, size_t capacity, size_t &count) const;
    /**
     * @brief Fordert im Worker einen zufälligen Titel der ganzen Karte an. Kein I/O, eine ältere Suche wird entwertet.
     * @return Kennung der Suche, null ohne bereite Karte. Browseraufträge bleiben unberührt.
     */
    uint32_t pickRandom();
    /** @brief Holt den Stand der letzten Zufallssuche ohne Warten oder Karten-I/O. */
    SdRandomSnapshot randomPick() const;
    /** @brief Entwertet eine laufende Zufallssuche, ihr Ergebnis wird nicht mehr veröffentlicht. */
    void cancelRandom() { m_randomId.fetch_add(1); }
    /** @brief Übergibt einen Coverauftrag ohne Dateizugriff aus dem Audioworker. */
    bool requestCover(const SdCoverRequest &request);
    /** @brief Entwertet Coverarbeit bei einem neuen Quellbefehl. */
    void cancelCover();
    /** @brief Liefert den kopierten Coverzustand ohne Warten. */
    SdCoverFrame cover() const;
    /** @brief Kopiert 64 x 64 bestätigte Pixel ohne Warten in einen eigenen UI-Puffer. */
    bool copyCover(uint32_t id, uint32_t revision, uint16_t *out) const;
    /** @brief Kopiert 256 x 256 bestätigte Coverpixel ohne Warten in den HTTP-Arbeitspuffer. */
    bool copyWebCover(uint32_t id, uint32_t revision, uint16_t *out) const;
    /** @brief Uploadempfang verwendet ausschließlich RAM, Dateioperationen bleiben im SD-Worker. */
    SdUploadService *upload() const { return m_upload; }
    /** @brief Prüft die Kartengeneration ohne I/O. */
    bool mediaValid(uint32_t generation) const;
    /** @brief Reserviert die Karte vor dem Öffnen einer Audiodatei. Nur der Audioworker darf dies aufrufen. */
    bool acquireFile(uint32_t generation);
    /** @brief Gibt das Nutzungsrecht erst nach dem Schließen aller Decoder-Dateihandles frei. */
    void releaseFile();
    /** @brief Serialisiert Karten-I/O, ausschließlich für SD- und Audioworker, niemals für UI-Aufrufe. Die Lese-Task des Decoders liest eine Audiodatei nach dem Kopf ohne diese Sperre, gleichzeitige Zugriffe sichern FATFS und Kartentreiber ab. */
    void lockIo();
    /** @brief Gibt die I/O-Serialisierung frei. */
    void unlockIo();

private:
    static void task(void *context);
    void run();
    bool inspectRoot(SdSnapshot &status);
    bool findSample(SdSnapshot &status, const char *path, unsigned depth, uint32_t &entries);
    struct RandomRequest { uint32_t id, generation; };
    /** @brief Geht von der Wurzel Ordner für Ordner zu einem zufälligen Eintrag, bis ein Titel erreicht ist. Nur im Worker, liest nach m_work. @return Found, NotFound, Error oder Searching bei Abbruch. */
    SdRandomSnapshot::State walkRandom(const RandomRequest &request, SdFileEntry &out);
    QueueHandle_t m_requests = nullptr;
    QueueHandle_t m_status = nullptr;
    struct BrowseRequest { uint32_t id, generation; char path[256]; };
    QueueHandle_t m_browseRequests = nullptr, m_browserStatus = nullptr;
    QueueHandle_t m_randomRequests = nullptr, m_randomStatus = nullptr; ///< Zufallssuche getrennt vom Browser, je ein Platz
    SemaphoreHandle_t m_ioMutex = nullptr, m_browserMutex = nullptr;
    SdFileEntry *m_entries = nullptr, *m_work = nullptr;
    SdCoverService *m_cover = nullptr;
    SdUploadService *m_upload = nullptr;
    uint32_t m_cacheId = 0;
    size_t m_cacheCount = 0;
    std::atomic<uint32_t> m_requestId{0}, m_generation{1};
    std::atomic<uint32_t> m_randomId{0}; ///< Kennung der gültigen Zufallssuche, jede neue Suche oder Absage erhöht sie
    std::atomic<bool> m_ready{false}, m_audioUsing{false};
};

#endif
