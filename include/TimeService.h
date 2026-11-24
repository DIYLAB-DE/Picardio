#ifndef PICARDIO_TIME_SERVICE_H
#define PICARDIO_TIME_SERVICE_H

#include "ClockTime.h"
#include "WifiService.h"
#include "PeripheralService.h"

/** @brief Einziger NTP-Besitzer, Systemzeit bleibt auch für spätere HTTPS- und Webnutzer verfügbar. */
class TimeService
{
public:
    /** @brief Startet den dauerhaft laufenden Worker ohne Warten auf WLAN oder NTP. */
    bool begin(const WifiService &wifi, PeripheralService &peripherals);
    /** @brief Kopiert den letzten bestätigten Kalenderstand ohne Systemzeit- oder Netzwerkabfrage. */
    TimeSnapshot snapshot() const;

private:
    static void task(void *context);
    void run();
    const WifiService *m_wifi = nullptr;
    PeripheralService *m_peripherals = nullptr;
    QueueHandle_t m_status = nullptr;
};

#endif
