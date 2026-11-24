#ifndef PICARDIO_PERIPHERAL_SERVICE_H
#define PICARDIO_PERIPHERAL_SERVICE_H

#include "DisplayOrientation.h"
#include "RtcPcf85063.h"
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Kopierter Hardwarestand, keine Registerzugriffe beim Lesen durch andere Tasks. */
struct PeripheralSnapshot
{
    bool initialized = false, imuReady = false, accelerationValid = false;
    RtcPcf85063::State rtc = RtcPcf85063::State::Unavailable;
    time_t bootUtc = 0, rtcWrittenUtc = 0;
    uint32_t bootReadMs = 0, measuredMs = 0;
    uint8_t rotation = DisplayOrientation::UNKNOWN;
    Qmi8658::Acceleration acceleration;
};

/** @brief Alleiniger Besitzer von Wire und beider Chips, unabhängig von Touch und Audio. */
class PeripheralService
{
public:
    /** @brief Legt begrenzte Queues an und startet den dauerhaften Hardwareworker. */
    bool begin();
    /** @brief Liefert eine sofortige Kopie, auch bei fehlender Hardware oder fehlgeschlagenem Workerstart. */
    PeripheralSnapshot snapshot() const;
    /** @brief Beauftragt das Nachstellen aus bestätigter Systemzeit, ausschließlich durch TimeService. */
    bool synchronizeRtc(time_t utc);
private:
    struct ClockRequest { time_t utc = 0; uint32_t requestedMs = 0; };
    static void task(void *context);
    void run();
    QueueHandle_t m_status = nullptr, m_clockRequest = nullptr;
};

#endif
