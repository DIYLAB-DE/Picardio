#ifndef PICARDIO_RTC_PCF85063_H
#define PICARDIO_RTC_PCF85063_H

#include "PeripheralI2c.h"
#include <ctime>

/** @brief PCF85063A mit UTC-Kalender, Stromverlustprüfung und Kennung im gepufferten RAM. */
class RtcPcf85063
{
public:
    enum class State : uint8_t { Unavailable, Invalid, Ready };
    /** @brief Verwendet den Bus des aufrufenden Peripherieworkers. */
    explicit RtcPcf85063(PeripheralI2c &bus) : m_bus(bus) {}
    /** @brief Liest nur eine laufende, plausible und als Picardio-UTC gekennzeichnete Uhr. */
    State read(time_t &utc);
    /** @brief Setzt bestätigte UTC-Zeit und kennzeichnet sie erst nach erfolgreichem Prüflesen. */
    bool set(time_t utc);
private:
    bool readCalendar(time_t &utc, bool requireMarker);
    PeripheralI2c &m_bus;
};

#endif
