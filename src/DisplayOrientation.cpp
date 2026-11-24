#include "DisplayOrientation.h"
#include "Project.h"
#include <cstdlib>

uint8_t DisplayOrientation::update(const Qmi8658::Acceleration &value, bool fresh, uint32_t now)
{
    constexpr int ONE_G = 16384;
    const int vertical = Picardio::IMU_VERTICAL_AXIS == 0 ? value.x : value.y;
    const int horizontal = Picardio::IMU_VERTICAL_AXIS == 0 ? value.y : value.x;
    const int64_t lengthSquared = int64_t(value.x) * value.x + int64_t(value.y) * value.y + int64_t(value.z) * value.z;
    uint8_t candidate = UNKNOWN;
    // Mindestens 30 Grad aufgerichtet, deutlicher als quer und ungefähr unter einfacher Schwerkraft.
    if (fresh && std::abs(vertical) >= ONE_G / 2 && std::abs(vertical) > std::abs(horizontal) + ONE_G / 8 &&
        lengthSquared >= int64_t(ONE_G * 3 / 4) * (ONE_G * 3 / 4) &&
        lengthSquared <= int64_t(ONE_G * 5 / 4) * (ONE_G * 5 / 4))
        candidate = (vertical > 0) == Picardio::IMU_ROTATION_ZERO_POSITIVE ? 0 : 2;
    if (candidate != m_candidate || now - m_lastSample > 250 || candidate == UNKNOWN)
    {
        m_candidate = candidate;
        m_since = now;
    }
    m_lastSample = now;
    return now - m_since >= 1000 ? m_candidate : UNKNOWN;
}

TouchPoint DisplayOrientation::mapTouch(TouchPoint point, uint8_t rotation)
{
    if (point.pressed && rotation == 2)
    {
        point.x = Picardio::DISPLAY_WIDTH - 1 - point.x;
        point.y = Picardio::DISPLAY_HEIGHT - 1 - point.y;
    }
    return point;
}
