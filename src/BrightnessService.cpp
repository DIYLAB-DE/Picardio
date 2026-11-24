#include "BrightnessService.h"
#include <nvs.h>
#include <freertos/task.h>

bool BrightnessService::begin()
{
    m_requests = xQueueCreate(1, sizeof(uint8_t));
    m_status = xQueueCreate(1, sizeof(BrightnessSnapshot));
    if (m_requests && m_status && xTaskCreatePinnedToCore(task, "picardio-light", 3072, this, 1, nullptr, 0) == pdPASS) return true;
    if (m_requests) vQueueDelete(m_requests);
    if (m_status) vQueueDelete(m_status);
    m_requests = m_status = nullptr;
    return false;
}

BrightnessSnapshot BrightnessService::snapshot() const
{
    BrightnessSnapshot value;
    if (m_status) xQueuePeek(m_status, &value, 0);
    else value.state = BrightnessSnapshot::State::Error;
    return value;
}

bool BrightnessService::request(uint32_t percent)
{
    if (!m_requests || percent < MIN_PERCENT || percent > MAX_PERCENT) return false;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return false;
    const uint8_t value = percent;
    if (xQueueSend(m_requests, &value, 0) == pdPASS) return true;
    m_busy.store(false);
    return false;
}

void BrightnessService::task(void *context) { static_cast<BrightnessService *>(context)->run(); }

void BrightnessService::run()
{
    BrightnessSnapshot value;
    nvs_handle_t handle;
    esp_err_t result = nvs_open("picardio", NVS_READONLY, &handle);
    if (result == ESP_OK)
    {
        uint8_t stored = 0;
        result = nvs_get_u8(handle, "brightness-v1", &stored);
        if (result == ESP_OK && stored >= MIN_PERCENT && stored <= MAX_PERCENT) value.percent = stored;
        else if (result == ESP_OK) result = ESP_ERR_INVALID_ARG;
        nvs_close(handle);
    }
    value.state = result == ESP_OK || result == ESP_ERR_NVS_NOT_FOUND ? BrightnessSnapshot::State::Ready : BrightnessSnapshot::State::Error;
    xQueueOverwrite(m_status, &value);
    m_busy.store(false);
    for (;;)
    {
        uint8_t requested;
        if (xQueueReceive(m_requests, &requested, portMAX_DELAY) != pdPASS) continue;
        ++value.revision;
        value.state = BrightnessSnapshot::State::Saving;
        xQueueOverwrite(m_status, &value);
        result = nvs_open("picardio", NVS_READWRITE, &handle);
        if (result == ESP_OK)
        {
            result = nvs_set_u8(handle, "brightness-v1", requested);
            if (result == ESP_OK) result = nvs_commit(handle);
            uint8_t checked = 0;
            if (result == ESP_OK) result = nvs_get_u8(handle, "brightness-v1", &checked);
            if (result == ESP_OK && checked != requested) result = ESP_FAIL;
            if (result != ESP_OK)
            {
                // Auch nach fehlgeschlagenem Prüflesen den zuletzt bestätigten Startwert wiederherstellen.
                if (nvs_set_u8(handle, "brightness-v1", value.percent) == ESP_OK) nvs_commit(handle);
            }
            nvs_close(handle);
        }
        if (result == ESP_OK) value.percent = requested;
        value.state = result == ESP_OK ? BrightnessSnapshot::State::Saved : BrightnessSnapshot::State::Error;
        xQueueOverwrite(m_status, &value);
        m_busy.store(false);
    }
}
