#include "SdUploadService.h"
#include "SdService.h"
#include "CoverImage.h"
#include "StringUtils.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cstdlib>

bool SdUploadService::begin()
{
    m_status = xQueueCreate(1, sizeof(SdUploadSnapshot));
    m_bytes = static_cast<uint8_t *>(heap_caps_malloc(CoverImage::MAX_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_decoder = heap_caps_malloc(CoverUpload::DECODER_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return m_status && m_bytes && m_decoder;
}

SdUploadService::~SdUploadService()
{
    if (m_status) vQueueDelete(m_status);
    free(m_bytes); free(m_decoder);
}

SdUploadSnapshot SdUploadService::snapshot() const
{
    SdUploadSnapshot value;
    if (m_status) xQueuePeek(m_status, &value, 0);
    return value;
}

uint32_t SdUploadService::receive(const char *folder, uint32_t media, size_t bytes, bool replace)
{
    if (!m_status || !CoverUpload::validFolder(folder) || bytes < 100 || bytes > CoverImage::MAX_BYTES || !m_sd.mediaValid(media)) return 0;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return 0;
    m_cancel.store(false);
    m_work = {};
    m_work.id = m_latest.fetch_add(1) + 1;
    if (!m_work.id) m_work.id = m_latest.fetch_add(1) + 1;
    m_work.phase = SdUploadSnapshot::Phase::Receiving;
    m_work.media = media;
    m_work.expected = bytes;
    stringutils::safeCopyUtf8(m_work.folder, folder);
    m_replace = replace;
    xQueueOverwrite(m_status, &m_work);
    return m_work.id;
}

bool SdUploadService::advance(size_t bytes)
{
    if (m_work.phase != SdUploadSnapshot::Phase::Receiving || bytes > m_work.expected - m_work.received || !m_sd.mediaValid(m_work.media)) return false;
    m_work.received += bytes;
    xQueueOverwrite(m_status, &m_work);
    return true;
}

bool SdUploadService::submit()
{
    if (m_work.phase != SdUploadSnapshot::Phase::Receiving || m_work.received != m_work.expected || !m_sd.mediaValid(m_work.media)) return false;
    m_work.phase = SdUploadSnapshot::Phase::Queued;
    xQueueOverwrite(m_status, &m_work);
    m_pending.store(true);
    return true;
}

void SdUploadService::finish(CoverUpload::Result result)
{
    m_work.phase = SdUploadSnapshot::Phase::Done;
    m_work.result = result;
    xQueueOverwrite(m_status, &m_work);
    m_busy.store(false);
}

void SdUploadService::abortReceive() { finish(CoverUpload::Result::Cancelled); }

bool SdUploadService::cancel(uint32_t id)
{
    if (!id || m_latest.load() != id || !m_busy.load()) return false;
    m_cancel.store(true);
    return true;
}

bool SdUploadService::process(char (&changedFolder)[256], uint32_t &media)
{
    if (!m_pending.exchange(false)) return false;
    m_work.phase = SdUploadSnapshot::Phase::Working;
    xQueueOverwrite(m_status, &m_work);
    class Access final : public CoverUpload::Access
    {
    public:
        Access(SdService &sd, uint32_t media, std::atomic<bool> &cancel) : m_sd(sd), m_media(media), m_cancel(cancel), m_started(millis()) {}
        void lock() override { m_sd.lockIo(); }
        void unlock() override { m_sd.unlockIo(); yield(); }
        void yield() override { vTaskDelay(pdMS_TO_TICKS(1)); }
        bool cancelled() override { return m_cancel.load() || !m_sd.mediaValid(m_media) || millis() - m_started > 30000; }
    private:
        SdService &m_sd;
        uint32_t m_media;
        std::atomic<bool> &m_cancel;
        uint32_t m_started;
    } access(m_sd, m_work.media, m_cancel);
    auto outcome = CoverUpload::save("/sdcard", m_work.folder, m_bytes, m_work.expected, m_replace, m_decoder, access);
    if (!m_sd.mediaValid(m_work.media)) outcome.result = CoverUpload::Result::Card;
    if (outcome.changed)
    {
        stringutils::safeCopyUtf8(changedFolder, m_work.folder);
        media = m_work.media;
    }
    finish(outcome.result);
    return outcome.changed;
}
