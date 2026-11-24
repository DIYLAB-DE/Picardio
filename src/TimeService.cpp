#include "TimeService.h"

#include <Arduino.h>
#include <atomic>
#include <cstdlib>
#include <esp_sntp.h>
#include <freertos/task.h>
#include <sys/time.h>

namespace
{
    // Der globale SNTP-Callback übergibt nur den bestätigten Zeitstempel an den einzigen Zeitworker.
    std::atomic<uint32_t> lastConfirmed{0};

    void synchronized(timeval *value)
    {
        if (value && ClockTime::plausible(value->tv_sec))
            lastConfirmed.store(static_cast<uint32_t>(value->tv_sec));
    }
}

bool TimeService::begin(const WifiService &wifi, PeripheralService &peripherals)
{
    if (m_status) return false;
    m_wifi = &wifi;
    m_peripherals = &peripherals;
    m_status = xQueueCreate(1, sizeof(TimeSnapshot));
    if (m_status && xTaskCreatePinnedToCore(task, "picardio-time", 3072, this, 1, nullptr, 0) == pdPASS)
        return true;
    if (m_status) vQueueDelete(m_status);
    m_status = nullptr;
    m_wifi = nullptr;
    m_peripherals = nullptr;
    return false;
}

TimeSnapshot TimeService::snapshot() const
{
    TimeSnapshot result;
    if (!m_status) result.state = TimeSnapshot::State::Unavailable;
    else xQueuePeek(m_status, &result, 0);
    return result;
}

void TimeService::task(void *context)
{
    static_cast<TimeService *>(context)->run();
    vTaskDelete(nullptr);
}

void TimeService::run()
{
    setenv("TZ", ClockTime::BERLIN_TZ, 1);
    tzset();
    esp_sntp_set_time_sync_notification_cb(synchronized);
    bool wasConnected = false;
    bool bootChecked = false;
    const uint32_t bootStarted = millis();
    time_t rtcConfirmed = 0, rtcQueued = 0;
    TimeSnapshot previous;
    while (true)
    {
        // Die einmalige RTC-Übernahme geschieht vor dem Start von SNTP, somit kann sie NTP nie zurückstellen.
        if (!bootChecked)
        {
            const auto hardware = m_peripherals->snapshot();
            if (!hardware.initialized && millis() - bootStarted < 1000)
            {
                vTaskDelay(pdMS_TO_TICKS(25));
                continue;
            }
            bootChecked = true;
            const uint32_t age = millis() - hardware.bootReadMs;
            const time_t utc = hardware.bootUtc + age / 1000;
            if (hardware.initialized && hardware.rtc == RtcPcf85063::State::Ready && age <= 5000 && ClockTime::plausible(utc))
            {
                const timeval initial{utc, static_cast<suseconds_t>((age % 1000) * 1000)};
                if (settimeofday(&initial, nullptr) == 0) rtcConfirmed = utc;
            }
        }
        const auto network = m_wifi->snapshot();
        const bool connected = network.state == WifiSnapshot::State::Connected;
        // configTzTime startet den asynchronen lwIP-SNTP-Client einschließlich DNS.
        // Ein neuer WLAN-Bezug startet ihn erneut, auch nach ausgebliebener erster Antwort.
        if (connected && !wasConnected)
            configTzTime(ClockTime::BERLIN_TZ, "pool.ntp.org", "time.cloudflare.com");
        wasConnected = connected;
        const time_t confirmed = lastConfirmed.load();
        const auto current = ClockTime::sample(time(nullptr), confirmed, connected, rtcConfirmed);
        if (current.valid && confirmed && confirmed != rtcQueued && m_peripherals->synchronizeRtc(current.unixSeconds))
            rtcQueued = confirmed;
        xQueueOverwrite(m_status, &current);
        if (current.state != previous.state || current.lastSync != previous.lastSync || current.source != previous.source)
        {
            Serial.printf("TIME state=%u valid=%u source=%u unix=%lld sync=%lld\n", static_cast<unsigned>(current.state),
                          current.valid, static_cast<unsigned>(current.source), static_cast<long long>(current.unixSeconds),
                          static_cast<long long>(current.lastSync));
            previous = current;
        }
        vTaskDelay(pdMS_TO_TICKS(250));
    }
}
