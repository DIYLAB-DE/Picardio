#ifndef PICARDIO_QMI8658_H
#define PICARDIO_QMI8658_H

#include "PeripheralI2c.h"

/** @brief QMI8658C, ausschließlich Beschleunigung für die Displaylage. */
class Qmi8658
{
public:
    struct Acceleration { int16_t x = 0, y = 0, z = 0; };
    /** @brief Verwendet ausschließlich den Bus des Peripherieworkers. */
    explicit Qmi8658(PeripheralI2c &bus) : m_bus(bus) {}
    /** @brief Prüft Chip-ID und Konfiguration, aktiviert ±2 g bei 31,25 Hz ohne Gyroskop. */
    bool begin();
    /** @brief Liefert nur frische, zusammenhängende Messwerte mit 16384 Schritten je g. */
    bool read(Acceleration &value);
private:
    PeripheralI2c &m_bus;
    uint32_t m_timestamp = 0;
    bool m_seen = false;
    bool m_ready = false;
};

#endif
