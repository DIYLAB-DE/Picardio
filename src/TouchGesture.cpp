#include "TouchGesture.h"

#include <cstdlib>
#include <algorithm>

TouchGesture::Event TouchGesture::update(const TouchPoint &point, uint32_t now)
{
    if (point.pressed)
    {
        if (!m_contact)
        {
            m_origin = point;
            m_maxDistance = 0;
            m_started = now;
        }
        m_contact = true;
        m_last = point;
        m_lastContact = now;
        const int dx = static_cast<int>(point.x) - m_origin.x;
        const int dy = static_cast<int>(point.y) - m_origin.y;
        m_maxDistance = std::max(m_maxDistance, std::max(std::abs(dx), std::abs(dy)));
        return {};
    }
    if (!m_contact || now - m_lastContact < 80) return {};
    m_contact = false;
    const int dx = static_cast<int>(m_last.x) - m_origin.x;
    const int dy = static_cast<int>(m_last.y) - m_origin.y;
    if (std::abs(dy) >= 28 && std::abs(dy) > std::abs(dx))
        return {dy < 0 ? Kind::Up : Kind::Down, m_origin};
    if (m_maxDistance <= 12)
        return {Kind::Tap, m_origin, m_lastContact - m_started};
    return {};
}
