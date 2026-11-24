#include "VolumeService.h"
#include <Arduino.h>
#include <nvs.h>
#include <freertos/task.h>
#include <algorithm>

bool VolumeService::begin()
{
    m_requests = xQueueCreate(1, sizeof(uint8_t));
    if (m_requests && xTaskCreatePinnedToCore(task, "picardio-volume", 3072, this, 1, nullptr, 0) == pdPASS) return true;
    if (m_requests) vQueueDelete(m_requests);
    m_requests = nullptr;
    m_ready.store(true);
    Serial.println("VOLUME Speicherworker nicht verfügbar, Lautstärke bleibt flüchtig.");
    return false;
}

bool VolumeService::adjust(int delta)
{
    if (!ready()) return false;
    const uint8_t next = std::clamp(static_cast<int>(value()) + delta, 0, 100);
    if (next == value()) return true;
    m_value.store(next);
    if (m_requests) xQueueOverwrite(m_requests, &next);
    return true;
}

void VolumeService::task(void *context) { static_cast<VolumeService *>(context)->run(); }

void VolumeService::run()
{
    uint8_t stored = DEFAULT_VOLUME;
    nvs_handle_t handle;
    esp_err_t result = nvs_open("picardio", NVS_READONLY, &handle);
    if (result == ESP_OK)
    {
        uint8_t checked = DEFAULT_VOLUME;
        result = nvs_get_u8(handle, "volume-v1", &checked);
        if (result == ESP_OK && checked <= 100) stored = checked;
        else if (result == ESP_OK) result = ESP_ERR_INVALID_ARG;
        nvs_close(handle);
    }
    m_value.store(stored);
    Serial.printf("VOLUME loaded=%d value=%u\n", static_cast<int>(result), stored);
    m_ready.store(true);
    bool confirmed = result == ESP_OK;
    for (;;)
    {
        uint8_t requested;
        if (xQueueReceive(m_requests, &requested, portMAX_DELAY) != pdPASS) continue;
        // Erst nach 300 ms ohne weitere Änderung schreiben, damit eine Tastenfolge nur einen NVS-Commit benötigt.
        uint8_t newer;
        while (xQueueReceive(m_requests, &newer, pdMS_TO_TICKS(300)) == pdPASS) requested = newer;
        if (confirmed && requested == stored) continue;
        result = nvs_open("picardio", NVS_READWRITE, &handle);
        if (result == ESP_OK)
        {
            result = nvs_set_u8(handle, "volume-v1", requested);
            if (result == ESP_OK) result = nvs_commit(handle);
            uint8_t checked = 255;
            if (result == ESP_OK) result = nvs_get_u8(handle, "volume-v1", &checked);
            if (result == ESP_OK && checked != requested) result = ESP_FAIL;
            nvs_close(handle);
        }
        confirmed = result == ESP_OK;
        if (confirmed) stored = requested;
        Serial.printf("VOLUME saved=%d value=%u\n", static_cast<int>(result), requested);
    }
}
