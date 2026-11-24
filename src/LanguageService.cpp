#include "LanguageService.h"
#include <nvs.h>
#include <freertos/task.h>

bool LanguageService::begin()
{
    m_requests = xQueueCreate(1, sizeof(Language));
    m_status = xQueueCreate(1, sizeof(LanguageSnapshot));
    if (m_requests && m_status && xTaskCreatePinnedToCore(task, "picardio-lang", 3072, this, 1, nullptr, 0) == pdPASS) return true;
    if (m_requests) vQueueDelete(m_requests);
    if (m_status) vQueueDelete(m_status);
    m_requests = m_status = nullptr;
    return false;
}

LanguageSnapshot LanguageService::snapshot() const
{
    LanguageSnapshot value;
    if (m_status) xQueuePeek(m_status, &value, 0);
    else value.state = LanguageSnapshot::State::Error;
    return value;
}

bool LanguageService::request(Language language)
{
    if (!m_requests || (language != Language::German && language != Language::English)) return false;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return false;
    if (xQueueSend(m_requests, &language, 0) == pdPASS) return true;
    m_busy.store(false);
    return false;
}

void LanguageService::task(void *context) { static_cast<LanguageService *>(context)->run(); }

void LanguageService::run()
{
    LanguageSnapshot value;
    nvs_handle_t handle;
    esp_err_t result = nvs_open("picardio", NVS_READONLY, &handle);
    if (result == ESP_OK)
    {
        uint8_t stored = 0;
        result = nvs_get_u8(handle, "language-v1", &stored);
        if (result == ESP_OK && stored <= 1) value.language = static_cast<Language>(stored);
        else if (result == ESP_OK) result = ESP_ERR_INVALID_ARG;
        nvs_close(handle);
    }
    value.state = result == ESP_OK || result == ESP_ERR_NVS_NOT_FOUND ? LanguageSnapshot::State::Ready : LanguageSnapshot::State::Error;
    xQueueOverwrite(m_status, &value);
    m_busy.store(false);
    for (;;)
    {
        Language requested;
        if (xQueueReceive(m_requests, &requested, portMAX_DELAY) != pdPASS) continue;
        value.state = LanguageSnapshot::State::Saving;
        xQueueOverwrite(m_status, &value);
        result = nvs_open("picardio", NVS_READWRITE, &handle);
        if (result == ESP_OK)
        {
            result = nvs_set_u8(handle, "language-v1", static_cast<uint8_t>(requested));
            if (result == ESP_OK) result = nvs_commit(handle);
            uint8_t checked = 255;
            if (result == ESP_OK) result = nvs_get_u8(handle, "language-v1", &checked);
            if (result == ESP_OK && checked != static_cast<uint8_t>(requested)) result = ESP_FAIL;
            if (result != ESP_OK)
            {
                // Ein unbestätigter Schreibvorgang soll auch nach einem Neustart den bisherigen Wert erhalten.
                esp_err_t restored = nvs_set_u8(handle, "language-v1", static_cast<uint8_t>(value.language));
                if (restored == ESP_OK) restored = nvs_commit(handle);
                // Scheitert auch die Rücknahme, den noch lesbaren Wert anzeigen und den Fehler beibehalten.
                if (restored != ESP_OK && nvs_get_u8(handle, "language-v1", &checked) == ESP_OK && checked <= 1)
                    value.language = static_cast<Language>(checked);
            }
            nvs_close(handle);
        }
        if (result == ESP_OK) value.language = requested;
        value.state = result == ESP_OK ? LanguageSnapshot::State::Saved : LanguageSnapshot::State::Error;
        xQueueOverwrite(m_status, &value);
        m_busy.store(false);
    }
}
