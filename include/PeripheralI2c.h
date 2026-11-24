#ifndef PICARDIO_PERIPHERAL_I2C_H
#define PICARDIO_PERIPHERAL_I2C_H

#include <cstddef>
#include <cstdint>

/** @brief Registerzugriff auf Wire, ausschließlich aus dem gemeinsamen RTC-/IMU-Worker. */
class PeripheralI2c
{
public:
    /** @brief Startet den getrennten Peripheriebus mit begrenzter Übertragungszeit. */
    bool begin();
    /** @brief Liest einen vollständigen Registerblock, Teilantworten gelten als Fehler. */
    bool read(uint8_t address, uint8_t reg, uint8_t *data, size_t length);
    /** @brief Schreibt einen Registerblock und prüft die Bestätigung. */
    bool write(uint8_t address, uint8_t reg, const uint8_t *data, size_t length);
    /** @brief Schreibt ein einzelnes Register. */
    bool writeByte(uint8_t address, uint8_t reg, uint8_t value) { return write(address, reg, &value, 1); }
private:
    bool m_ready = false;
};

#endif
