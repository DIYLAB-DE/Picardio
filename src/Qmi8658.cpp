#include "Qmi8658.h"

namespace
{
    constexpr uint8_t ADDRESS = 0x6B; // SA0 liegt laut Schaltplan auf GND.
    uint32_t timestamp(const uint8_t *data) { return data[0] | (uint32_t(data[1]) << 8) | (uint32_t(data[2]) << 16); }
    int16_t axis(const uint8_t *data)
    {
        const int value = data[0] | (unsigned(data[1]) << 8);
        return static_cast<int16_t>(value >= 32768 ? value - 65536 : value);
    }
}

bool Qmi8658::begin()
{
    m_ready = m_seen = false;
    uint8_t id = 0;
    if (!m_bus.read(ADDRESS, 0, &id, 1) || id != 0x05) return false;
    // Konfiguration nur bei abgeschalteten Sensoren, FIFO und Gyroskop bleiben unbenutzt.
    const uint8_t settings[][2] = {{0x08, 0x00}, {0x02, 0x60}, {0x14, 0x00}, {0x03, 0x08},
                                   {0x06, 0x07}, {0x08, 0x01}};
    for (const auto &setting : settings)
    {
        uint8_t checked = 0;
        if (!m_bus.writeByte(ADDRESS, setting[0], setting[1]) ||
            !m_bus.read(ADDRESS, setting[0], &checked, 1) || checked != setting[1]) return false;
    }
    m_ready = true;
    return true;
}

bool Qmi8658::read(Acceleration &value)
{
    value = {};
    uint8_t status = 0, data[11]{}, after[3]{};
    if (!m_ready || !m_bus.read(ADDRESS, 0x2E, &status, 1) || !(status & 1) ||
        !m_bus.read(ADDRESS, 0x30, data, sizeof(data)) || !m_bus.read(ADDRESS, 0x30, after, sizeof(after))) return false;
    const uint32_t stamp = timestamp(data);
    // Ein Messwechsel während des Blocklesens oder ein stehengebliebener Sensor zählt nicht zur Haltezeit.
    if (stamp != timestamp(after) || (m_seen && stamp == m_timestamp)) return false;
    m_seen = true;
    m_timestamp = stamp;
    value = {axis(data + 5), axis(data + 7), axis(data + 9)};
    return true;
}
