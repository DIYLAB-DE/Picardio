#ifndef PICARDIO_TOUCH_CST328_H
#define PICARDIO_TOUCH_CST328_H

#include <cstddef>
#include <cstdint>

/** @brief Einzelberührung in nativen Hochformatkoordinaten. */
struct TouchPoint
{
    uint16_t x = 0;
    uint16_t y = 0;
    bool pressed = false;
};

/** @brief CST328 am separaten Touch-I2C-Bus, keine Kalibrierung im Treiber. */
class TouchCst328
{
public:
    /** @brief Startet den Bus und prüft Signatur und Auflösung des Controllers. */
    bool begin();
    /** @brief Liest einen Kontakt. Fehler liefern false und keinen alten Kontakt. */
    bool read(TouchPoint &point);
    /** @brief Kennung aus dem Controllerregister D202, nur nach begin() gültig. */
    uint16_t chipType() const { return m_chipType; }
    /** @brief Unveränderte Sensorauflösung zur Diagnose der Orientierung. */
    uint16_t width() const { return m_width; }
    /** @brief Unveränderte Sensorhöhe zur Diagnose der Orientierung. */
    uint16_t height() const { return m_height; }
    /** @brief Liefert die Anzahl fehlgeschlagener Übertragungen oder Datenprüfungen. */
    uint32_t errors() const { return m_errors; }

private:
    bool writeRegister(uint16_t reg, const uint8_t *data = nullptr, size_t length = 0);
    bool readRegister(uint16_t reg, uint8_t *data, size_t length);
    bool m_ready = false;
    uint16_t m_chipType = 0;
    uint16_t m_width = 0;
    uint16_t m_height = 0;
    uint32_t m_errors = 0;
};

#endif
