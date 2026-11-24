#ifndef PICARDIO_SD_UPLOAD_SERVICE_H
#define PICARDIO_SD_UPLOAD_SERVICE_H

#include "CoverUpload.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

class SdService;

/** @brief Kopierter Uploadstand, getrennt von Audio- und Browserzuständen. */
struct SdUploadSnapshot
{
    enum class Phase : uint8_t { Idle, Receiving, Queued, Working, Done };
    Phase phase = Phase::Idle;
    CoverUpload::Result result = CoverUpload::Result::Error;
    uint32_t id = 0, media = 0, received = 0, expected = 0;
    char folder[256] = {};
};

/** @brief Ein wiederverwendbarer Empfangspuffer. Schreiben und Prüfung gehören ausschließlich dem SD-Worker. */
class SdUploadService
{
public:
    /** @brief Verwendet den bestehenden Kartenbesitzer. */
    explicit SdUploadService(SdService &sd) : m_sd(sd) {}
    /** @brief Reserviert Empfangs- und Decoderpuffer einmalig im PSRAM. */
    bool begin();
    /** @brief Gibt Ressourcen bei fehlgeschlagenem Dienststart frei. */
    ~SdUploadService();
    SdUploadService(const SdUploadService &) = delete;
    SdUploadService &operator=(const SdUploadService &) = delete;
    /** @brief Reserviert exklusiv den HTTP-Empfang, null bei ungültigem oder belegtem Ziel. */
    uint32_t receive(const char *folder, uint32_t media, size_t bytes, bool replace);
    /** @brief Liefert den verbleibenden Empfangsbereich ausschließlich an den HTTP-Task. */
    uint8_t *buffer() { return m_bytes + m_work.received; }
    /** @brief Bestätigt einen vollständig empfangenen Block. Nur HTTP-Task während Receiving. */
    bool advance(size_t bytes);
    /** @brief Übergibt ausschließlich einen vollständigen Empfang an den SD-Worker. */
    bool submit();
    /** @brief Verwirft einen unvollständigen HTTP-Empfang ohne Dateizugriff. */
    void abortReceive();
    /** @brief Bricht ausschließlich die angegebene noch aktive Übertragung ab. */
    bool cancel(uint32_t id);
    /** @brief Führt höchstens einen Schreibauftrag im SD-Worker aus und meldet ein geändertes Cover. */
    bool process(char (&changedFolder)[256], uint32_t &media);
    /** @brief Liest den kopierten Stand ohne Warten. */
    SdUploadSnapshot snapshot() const;
private:
    void finish(CoverUpload::Result result);
    SdService &m_sd;
    uint8_t *m_bytes = nullptr;
    void *m_decoder = nullptr;
    QueueHandle_t m_status = nullptr;
    SdUploadSnapshot m_work;
    std::atomic<bool> m_busy{false}, m_pending{false}, m_cancel{false};
    std::atomic<uint32_t> m_latest{0};
    bool m_replace = false;
};

#endif
