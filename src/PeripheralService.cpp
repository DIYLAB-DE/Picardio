#include "PeripheralService.h"
#include "ClockTime.h"
#include <Arduino.h>
#include <freertos/task.h>

bool PeripheralService::begin()
{
    if (m_status) return false;
    m_status = xQueueCreate(1, sizeof(PeripheralSnapshot));
    m_clockRequest = xQueueCreate(1, sizeof(ClockRequest));
    if (m_status && m_clockRequest && xTaskCreatePinnedToCore(task, "picardio-i2c", 3072, this, 1, nullptr, 0) == pdPASS)
        return true;
    if (m_status) vQueueDelete(m_status);
    if (m_clockRequest) vQueueDelete(m_clockRequest);
    m_status = m_clockRequest = nullptr;
    return false;
}

PeripheralSnapshot PeripheralService::snapshot() const
{
    PeripheralSnapshot result;
    if (m_status) xQueuePeek(m_status, &result, 0);
    else result.initialized = true;
    return result;
}

bool PeripheralService::synchronizeRtc(time_t utc)
{
    if (!m_clockRequest || !ClockTime::plausible(utc)) return false;
    const ClockRequest request{utc, millis()};
    return xQueueOverwrite(m_clockRequest, &request) == pdTRUE;
}

void PeripheralService::task(void *context)
{
    static_cast<PeripheralService *>(context)->run();
    vTaskDelete(nullptr);
}

void PeripheralService::run()
{
    PeripheralI2c bus;
    RtcPcf85063 rtc(bus);
    Qmi8658 imu(bus);
    DisplayOrientation orientation;
    PeripheralSnapshot current;
    const bool busReady = bus.begin();
    if (busReady) current.rtc = rtc.read(current.bootUtc);
    current.bootReadMs = millis();
    current.initialized = true;
    xQueueOverwrite(m_status, &current);
    current.imuReady = busReady && imu.begin();
    Serial.printf("PERIPHERAL bus=%u rtc=%u utc=%lld imu=%u\n", busReady, static_cast<unsigned>(current.rtc),
                  static_cast<long long>(current.bootUtc), current.imuReady);
    ClockRequest pending;
    uint8_t attempts = 0;
    uint32_t lastAttempt = 0;
    bool wasFresh = false;
    uint8_t previousRotation = DisplayOrientation::UNKNOWN;
    while (true)
    {
        const uint32_t now = millis();
        ClockRequest request;
        if (xQueueReceive(m_clockRequest, &request, 0) == pdTRUE)
        {
            pending = request;
            attempts = 0;
        }
        if (pending.utc && (attempts == 0 || now - lastAttempt >= 5000))
        {
            lastAttempt = now;
            ++attempts;
            const uint32_t age = now - pending.requestedMs;
            const time_t utc = pending.utc + age / 1000;
            const bool written = age <= 15000 && rtc.set(utc);
            if (written) current.rtcWrittenUtc = utc;
            time_t checked = 0;
            current.rtc = rtc.read(checked);
            Serial.printf("RTC sync=%u attempt=%u state=%u utc=%lld\n", written, attempts,
                          static_cast<unsigned>(current.rtc), static_cast<long long>(checked));
            if (written || attempts >= 3) pending = {};
        }
        current.accelerationValid = current.imuReady && imu.read(current.acceleration);
        current.measuredMs = millis();
        current.rotation = orientation.update(current.acceleration, current.accelerationValid, current.measuredMs);
        if (current.accelerationValid != wasFresh || current.rotation != previousRotation)
        {
            Serial.printf("LAGE fresh=%u rotation=%u raw=%d,%d,%d\n", current.accelerationValid, current.rotation,
                          current.acceleration.x, current.acceleration.y, current.acceleration.z);
            wasFresh = current.accelerationValid;
            previousRotation = current.rotation;
        }
        xQueueOverwrite(m_status, &current);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}
