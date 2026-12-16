#ifndef PICARDIO_TOUCH_GESTURE_H
#define PICARDIO_TOUCH_GESTURE_H

#include "TouchController.h"

/** @brief Trennt Tippen und vertikales Wischen erst nach dem Loslassen. Kurze Leselücken sind erlaubt. */
class TouchGesture
{
public:
    enum class Kind : uint8_t { None, Tap, Up, Down };
    struct Event { Kind kind = Kind::None; TouchPoint origin{}; uint32_t heldMs = 0; };
    /** @brief Übernimmt einen Touchpunkt. Jede Berührung liefert höchstens ein Bedienereignis. */
    Event update(const TouchPoint &point, uint32_t now);
    /** @brief Einschließlich der kurzen Leselücke bis zum abgeschlossenen Loslassereignis. */
    bool active() const { return m_contact; }
private:
    TouchPoint m_origin;
    TouchPoint m_last;
    uint32_t m_lastContact = 0, m_started = 0;
    int m_maxDistance = 0;
    bool m_contact = false;
};

#endif
