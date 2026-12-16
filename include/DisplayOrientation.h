#ifndef PICARDIO_DISPLAY_ORIENTATION_H
#define PICARDIO_DISPLAY_ORIENTATION_H

#include "Qmi8658.h"
#include "TouchController.h"

/** @brief Entprellt die beiden Hochformatlagen ohne Buszugriff oder Zeichenoperationen. */
class DisplayOrientation
{
public:
    static constexpr uint8_t UNKNOWN = 255;
    /** @brief Verarbeitet frische Beschleunigung. Unklare Lage oder Lesefehler verwerfen die Haltezeit. */
    uint8_t update(const Qmi8658::Acceleration &value, bool fresh, uint32_t now);
    /** @brief Überträgt native Touchkoordinaten in dieselbe Hochformatlage wie das Display. */
    static TouchPoint mapTouch(TouchPoint point, uint8_t rotation);
private:
    uint8_t m_candidate = UNKNOWN;
    uint32_t m_since = 0, m_lastSample = 0;
};

#endif
