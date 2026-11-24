#ifndef PICARDIO_SD_COVER_SERVICE_H
#define PICARDIO_SD_COVER_SERVICE_H

#include "CoverImage.h"
#include <LovyanGFX.hpp>
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>

class SdService;

/** @brief Coverarbeit im vorhandenen SD-Worker. Übergabe an die UI ausschließlich über feste RAM-Puffer. */
class SdCoverService
{
public:
    /** @brief Verwendet Kartenstatus und I/O-Sperre des bestehenden SD-Dienstes. */
    explicit SdCoverService(SdService &sd) : m_sd(sd) {}
    /** @brief Reserviert einmalig Bilddaten, Arbeitsfläche und Übergabepixel im PSRAM. */
    bool begin();
    /** @brief Gibt Ressourcen eines nicht gestarteten Dienstes wieder frei. */
    ~SdCoverService();
    SdCoverService(const SdCoverService &) = delete;
    SdCoverService &operator=(const SdCoverService &) = delete;
    /** @brief Kopiert einen Audioauftrag ohne Dateioperationen oder Warten. */
    bool request(SdCoverRequest request);
    /** @brief Entwertet wartende und laufende Arbeit bei einem neuen Audioquellbefehl. */
    void cancel();
    /** @brief Bearbeitet höchstens einen Auftrag, ausschließlich im SD-Worker vor dessen Kartenprüfung. */
    void process();
    /** @brief Kopiert den aktuellen Zustand ohne Wartezeit. */
    SdCoverFrame frame() const;
    /** @brief Kopiert einen bestätigten Pixelsatz in einen vorab angelegten UI-Puffer. */
    bool copyPixels(uint32_t id, uint32_t revision, uint16_t *out) const;
    /** @brief Kopiert die bestätigten 256 x 256 Webpixel ohne Warten in einen eigenen HTTP-Puffer. */
    bool copyWebPixels(uint32_t id, uint32_t revision, uint16_t *out) const;
    /** @brief Entwertet nach bestätigtem Upload nur das betroffene Ordnercover. Ausschließlich SD-Worker. */
    void uploaded(const char *folder, uint32_t media);

private:
    bool current() const;
    size_t read(const char *path, uint32_t offset, uint32_t length);
    bool decode(size_t length, bool allowPng);
    bool copy(uint32_t id, uint32_t revision, uint16_t *out, bool web) const;
    void finish(SdCoverFrame::State state, bool folder, bool cached = false);
    SdService &m_sd;
    QueueHandle_t m_requests = nullptr, m_status = nullptr;
    SemaphoreHandle_t m_mutex = nullptr;
    lgfx::LGFX_Sprite m_canvas;
    uint8_t *m_bytes = nullptr;
    uint16_t *m_pixels = nullptr, *m_webPixels = nullptr;
    std::atomic<uint32_t> m_latest{0};
    uint32_t m_pixelsId = 0, m_pixelsRevision = 0, m_folderMedia = 0;
    bool m_reload = false;
    bool m_folderInPixels = false;
    char m_folderPath[256] = {};
    SdCoverRequest m_work;
};

#endif
