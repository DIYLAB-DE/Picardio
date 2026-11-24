// Ordnerpriorität und Bildskalierung nach RetroRadioCrowPanel10, GPL-3.0. Herkunft in docs/LIZENZEN.md.
#include "SdCoverService.h"
#include "SdService.h"
#include "LcarsTheme.h"
#include <esp_heap_caps.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

bool SdCoverService::begin()
{
    m_requests = xQueueCreate(1, sizeof(SdCoverRequest));
    m_status = xQueueCreate(1, sizeof(SdCoverFrame));
    m_mutex = xSemaphoreCreateMutex();
    m_bytes = static_cast<uint8_t *>(heap_caps_malloc(CoverImage::MAX_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_pixels = static_cast<uint16_t *>(heap_caps_malloc(CoverImage::SIZE * CoverImage::SIZE * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_webPixels = static_cast<uint16_t *>(heap_caps_malloc(CoverImage::WEB_SIZE * CoverImage::WEB_SIZE * sizeof(uint16_t), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_canvas.setPsram(true);
    m_canvas.setColorDepth(16);
    return m_requests && m_status && m_mutex && m_bytes && m_pixels && m_webPixels && m_canvas.createSprite(CoverImage::DECODE_SIZE, CoverImage::DECODE_SIZE);
}

SdCoverService::~SdCoverService()
{
    if (m_requests) vQueueDelete(m_requests);
    if (m_status) vQueueDelete(m_status);
    if (m_mutex) vSemaphoreDelete(m_mutex);
    m_canvas.deleteSprite();
    free(m_bytes); free(m_pixels); free(m_webPixels);
}

bool SdCoverService::request(SdCoverRequest request)
{
    char folder[256];
    if (!m_sd.mediaValid(request.media) || !CoverImage::folderPath(request.path, folder)) return false;
    request.id = m_latest.fetch_add(1) + 1;
    if (!request.id) request.id = m_latest.fetch_add(1) + 1;
    SdCoverFrame pending{SdCoverFrame::State::Loading, request.id, request.playback, request.media, false};
    xQueueOverwrite(m_status, &pending);
    return xQueueOverwrite(m_requests, &request) == pdPASS;
}

void SdCoverService::cancel() { m_latest.fetch_add(1); }
bool SdCoverService::current() const { return m_work.id == m_latest.load() && m_sd.mediaValid(m_work.media); }

SdCoverFrame SdCoverService::frame() const
{
    SdCoverFrame result;
    xQueuePeek(m_status, &result, 0);
    if (result.id != m_latest.load() || !m_sd.mediaValid(result.media)) return {};
    return result;
}

bool SdCoverService::copyPixels(uint32_t id, uint32_t revision, uint16_t *out) const
{
    return copy(id, revision, out, false);
}

bool SdCoverService::copyWebPixels(uint32_t id, uint32_t revision, uint16_t *out) const
{
    return copy(id, revision, out, true);
}

bool SdCoverService::copy(uint32_t id, uint32_t revision, uint16_t *out, bool web) const
{
    if (!out || id != m_latest.load() || xSemaphoreTake(m_mutex, 0) != pdPASS) return false;
    const bool valid = id == m_pixelsId && revision == m_pixelsRevision;
    const int size = web ? CoverImage::WEB_SIZE : CoverImage::SIZE;
    if (valid) memcpy(out, web ? m_webPixels : m_pixels, size * size * sizeof(uint16_t));
    xSemaphoreGive(m_mutex);
    return valid;
}

size_t SdCoverService::read(const char *path, uint32_t offset, uint32_t length)
{
    if (!current()) return 0;
    char full[272];
    const int n = std::snprintf(full, sizeof(full), "/sdcard%s", path);
    if (n < 0 || static_cast<size_t>(n) >= sizeof(full)) return 0;
    m_sd.lockIo();
    FILE *file = std::fopen(full, "rb");
    long size = -1;
    if (file && !std::fseek(file, 0, SEEK_END)) size = std::ftell(file);
    if (!length && size > 0 && static_cast<uint64_t>(size) <= CoverImage::MAX_BYTES) length = size;
    bool ok = file && size >= 0 && CoverImage::validRange(size, offset, length) && !std::fseek(file, offset, SEEK_SET);
    m_sd.unlockIo();
    size_t used = 0;
    while (ok && used < length && current())
    {
        m_sd.lockIo();
        const size_t chunk = std::fread(m_bytes + used, 1, std::min<size_t>(4096, length - used), file);
        m_sd.unlockIo();
        ok = chunk > 0;
        used += chunk;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    // Der SD-Worker schließt jeden Handle, bevor er Kartenverlust prüfen und aushängen kann.
    m_sd.lockIo();
    if (file) std::fclose(file);
    m_sd.unlockIo();
    return ok && used == length && current() ? used : 0;
}

bool SdCoverService::decode(size_t length, bool allowPng)
{
    const auto header = CoverImage::inspect(m_bytes, length, allowPng);
    if (!current() || header.format == CoverImage::Format::None) return false;
    const float scale = std::max(float(CoverImage::DECODE_SIZE) / header.width, float(CoverImage::DECODE_SIZE) / header.height);
    const int x = (CoverImage::DECODE_SIZE - static_cast<int>(lroundf(header.width * scale))) / 2;
    const int y = (CoverImage::DECODE_SIZE - static_cast<int>(lroundf(header.height * scale))) / 2;
    m_canvas.fillScreen(LcarsTheme::BACKGROUND);
    const auto *data = m_bytes + header.offset;
    const size_t size = length - header.offset;
    const bool ok = header.format == CoverImage::Format::Png ? m_canvas.drawPng(data, size, x, y, 0, 0, 0, 0, scale, scale) : m_canvas.drawJpg(data, size, x, y, 0, 0, 0, 0, scale, scale);
    if (!ok || !current()) return false;
    // Nach der Dekodierung dient der Eingabepuffer als Arbeitsfläche für beide Zielgrößen.
    // Bis zur gemeinsamen Veröffentlichung bleiben die bisherigen Cachepixel unberührt.
    static_assert((CoverImage::SIZE * CoverImage::SIZE + CoverImage::WEB_SIZE * CoverImage::WEB_SIZE) * sizeof(uint16_t) <= CoverImage::MAX_BYTES, "Zielbilder überschreiten Cover-Arbeitspuffer");
    auto *small = reinterpret_cast<uint16_t *>(m_bytes);
    auto *web = small + CoverImage::SIZE * CoverImage::SIZE;
    const auto pixel = [this](int px, int py) { return m_canvas.readPixel(px, py); };
    for (int row = 0; row < CoverImage::WEB_SIZE; ++row)
    {
        if (!current()) return false;
        CoverImage::averageRow<CoverImage::DECODE_SIZE, CoverImage::WEB_SIZE>(row, web + row * CoverImage::WEB_SIZE, pixel);
        if (row < CoverImage::SIZE)
            CoverImage::averageRow<CoverImage::DECODE_SIZE, CoverImage::SIZE>(row, small + row * CoverImage::SIZE, pixel);
        if ((row & 7) == 7) vTaskDelay(pdMS_TO_TICKS(1));
    }
    return current();
}

void SdCoverService::finish(SdCoverFrame::State state, bool folder, bool cached)
{
    if (!current()) return;
    SdCoverFrame result{state, m_work.id, m_work.playback, m_work.media, folder};
    if (state == SdCoverFrame::State::Ready)
    {
        xSemaphoreTake(m_mutex, portMAX_DELAY);
        if (!cached)
        {
            constexpr size_t smallBytes = CoverImage::SIZE * CoverImage::SIZE * sizeof(uint16_t);
            memcpy(m_pixels, m_bytes, smallBytes);
            memcpy(m_webPixels, m_bytes + smallBytes, CoverImage::WEB_SIZE * CoverImage::WEB_SIZE * sizeof(uint16_t));
        }
        m_pixelsId = m_work.id;
        result.revision = ++m_pixelsRevision;
        m_folderInPixels = folder;
        if (folder && !cached)
        {
            CoverImage::folderPath(m_work.path, m_folderPath);
            m_folderMedia = m_work.media;
        }
        xSemaphoreGive(m_mutex);
    }
    if (current()) xQueueOverwrite(m_status, &result);
    Serial.printf("SD COVER state=%u id=%lu playback=%lu media=%lu folder=%u cached=%u path=%s\n", static_cast<unsigned>(state), static_cast<unsigned long>(m_work.id), static_cast<unsigned long>(m_work.playback), static_cast<unsigned long>(m_work.media), folder, cached, m_work.path);
}

void SdCoverService::process()
{
    const bool requested = xQueueReceive(m_requests, &m_work, 0) == pdPASS;
    if (!requested && !m_reload) return;
    m_reload = false;
    if (!current()) return;
    char folder[256];
    if (!CoverImage::folderPath(m_work.path, folder)) return;
    if (m_folderInPixels && m_folderMedia == m_work.media && !strcmp(folder, m_folderPath))
    {
        finish(SdCoverFrame::State::Ready, true, true);
        return;
    }
    const size_t folderBytes = read(folder, 0, 0);
    if (folderBytes && decode(folderBytes, false))
    {
        finish(SdCoverFrame::State::Ready, true);
        return;
    }
    if (m_work.invalidEmbedded || (m_work.length && !CoverImage::validRange(UINT64_MAX, m_work.offset, m_work.length)))
    {
        finish(SdCoverFrame::State::Error, false);
        return;
    }
    if (!m_work.length) { finish(SdCoverFrame::State::Missing, false); return; }
    const size_t embedded = read(m_work.path, m_work.offset, m_work.length);
    const bool ok = embedded && decode(embedded, true);
    finish(ok ? SdCoverFrame::State::Ready : SdCoverFrame::State::Error, false);
}

void SdCoverService::uploaded(const char *folder, uint32_t media)
{
    if (m_folderMedia == media && CoverImage::inFolder(m_folderPath, folder)) m_folderInPixels = false;
    // Wiederverwendung der aktuellen Anforderung vermeidet ein Überholen neuer Audioaufträge.
    if (current() && m_work.media == media && CoverImage::inFolder(m_work.path, folder)) m_reload = true;
}
