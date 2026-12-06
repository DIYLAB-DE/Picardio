#include "TouchController.h"

#include <Arduino.h>
#include <Wire.h>

#include "BoardPins.h"
#include "Project.h"

namespace
{
    constexpr uint16_t INFO_MODE = 0xD101;
    constexpr uint16_t NORMAL_MODE = 0xD109;
    constexpr uint16_t INFO_REGISTER = 0xD1F4;
    constexpr uint16_t CONTACT_COUNT = 0xD005;
    constexpr uint16_t CONTACT_DATA = 0xD000;
    constexpr uint32_t V2_CONTACT_DATA = 0xD0070000;
    constexpr uint32_t V2_END_READ = 0xD00002AB;

    uint16_t littleEndian16(const uint8_t *data)
    {
        return static_cast<uint16_t>(data[0] | (data[1] << 8));
    }
}

const char *TouchController::name() const
{
    switch (m_kind)
    {
    case Kind::Cst328: return "CST328";
    case Kind::Cst3530: return "CST3530";
    default: return "keiner";
    }
}

const char *TouchController::statusName(Status status)
{
    switch (status)
    {
    case Status::Unchecked: return "nicht geprüft";
    case Status::Ready: return "bereit";
    case Status::BusError: return "Busstart fehlgeschlagen";
    case Status::Missing: return "keine I2C-Antwort";
    case Status::WriteError: return "I2C-Schreibfehler";
    case Status::ShortRead: return "I2C-Lesedaten unvollständig";
    case Status::InvalidData: return "ungültige Kennung oder Kontaktdaten";
    case Status::InvalidCoordinates: return "Auflösung oder Koordinaten ungültig";
    }
    return "unbekannt";
}

bool TouchController::probe()
{
    Wire1.beginTransmission(address());
    if (Wire1.endTransmission(true) == 0) return true;
    m_status = Status::Missing;
    return false;
}

bool TouchController::writeRegister(uint32_t reg, const uint8_t *data, size_t length, bool stop)
{
    Wire1.beginTransmission(address());
    if (m_kind == Kind::Cst3530)
    {
        Wire1.write(static_cast<uint8_t>(reg >> 24));
        Wire1.write(static_cast<uint8_t>(reg >> 16));
    }
    Wire1.write(static_cast<uint8_t>(reg >> 8));
    Wire1.write(static_cast<uint8_t>(reg));
    if (length)
        Wire1.write(data, length);
    if (Wire1.endTransmission(stop) == 0) return true;
    m_status = Status::WriteError;
    return false;
}

bool TouchController::readRegister(uint32_t reg, uint8_t *data, size_t length)
{
    // CST3530 benötigt einen Repeated Start zwischen Befehl und Antwort.
    if (!writeRegister(reg, nullptr, 0, m_kind != Kind::Cst3530))
        return false;
    if (Wire1.requestFrom(address(), length, true) != length)
    {
        m_status = Status::ShortRead;
        return false;
    }
    for (size_t index = 0; index < length; ++index)
        data[index] = static_cast<uint8_t>(Wire1.read());
    return true;
}

bool TouchController::begin()
{
    m_ready = false;
    m_chipType = m_width = m_height = 0;
    m_errors = 0;
    m_kind = Kind::None;
    m_status = m_v1Status = m_v2Status = Status::Unchecked;
    Wire1.setTimeOut(10);
    if (!Wire1.begin(BoardPins::TOUCH_SDA, BoardPins::TOUCH_SCL, BoardPins::TOUCH_I2C_HZ))
    {
        m_status = Status::BusError;
        return false;
    }
    pinMode(BoardPins::TOUCH_INT, INPUT);
    pinMode(BoardPins::TOUCH_RST, OUTPUT);
    m_kind = Kind::Cst328;
    m_ready = beginCst328();
    m_v1Status = m_ready ? Status::Ready : m_status;
    if (!m_ready)
    {
        m_chipType = m_width = m_height = 0;
        m_kind = Kind::Cst3530;
        m_ready = beginCst3530();
        m_v2Status = m_ready ? Status::Ready : m_status;
    }
    if (!m_ready)
    {
        m_kind = Kind::None;
        m_chipType = m_width = m_height = 0;
    }
    else m_status = Status::Ready;
    return m_ready;
}

bool TouchController::beginCst328()
{
    digitalWrite(BoardPins::TOUCH_RST, HIGH);
    delay(50);
    digitalWrite(BoardPins::TOUCH_RST, LOW);
    delay(5);
    digitalWrite(BoardPins::TOUCH_RST, HIGH);
    delay(50);

    if (!probe()) return false;
    uint8_t info[24] = {};
    const bool entered = writeRegister(INFO_MODE);
    delay(10);
    const bool received = entered && readRegister(INFO_REGISTER, info, sizeof(info));
    const bool normal = writeRegister(NORMAL_MODE);
    if (!received || !normal)
        return false;
    if (littleEndian16(info + 10) != 0xCACA)
    {
        m_status = Status::InvalidData;
        return false;
    }

    m_width = littleEndian16(info + 4);
    m_height = littleEndian16(info + 6);
    m_chipType = littleEndian16(info + 14);
    if (m_width == Picardio::DISPLAY_WIDTH && m_height == Picardio::DISPLAY_HEIGHT) return true;
    m_status = Status::InvalidCoordinates;
    return false;
}

bool TouchController::beginCst3530()
{
    digitalWrite(BoardPins::TOUCH_RST, LOW);
    delay(100);
    digitalWrite(BoardPins::TOUCH_RST, HIGH);
    delay(500);
    if (!probe()) return false;
    // Die Auflösung stammt aus den Boarddaten, nicht aus einem Identifikationsregister.
    m_width = Picardio::DISPLAY_WIDTH;
    m_height = Picardio::DISPLAY_HEIGHT;
    TouchPoint point;
    return readCst3530(point);
}

bool TouchController::read(TouchPoint &point)
{
    point = {};
    if (!m_ready)
        return false;
    const bool ok = m_kind == Kind::Cst328 ? readCst328(point) : readCst3530(point);
    if (ok) m_status = Status::Ready;
    else
    {
        point = {};
        ++m_errors;
    }
    return ok;
}

bool TouchController::readCst328(TouchPoint &point)
{
    uint8_t count = 0;
    uint8_t data[5] = {};
    bool ok = readRegister(CONTACT_COUNT, &count, 1);
    const uint8_t contacts = count & 0x0F;
    if (ok && contacts > 0 && contacts <= 5)
        ok = readRegister(CONTACT_DATA, data, sizeof(data));

    // Auch nach einem ungültigen Paket den Controller für das nächste freigeben.
    constexpr uint8_t clear = 0;
    const bool cleared = writeRegister(CONTACT_COUNT, &clear, 1);
    if (!ok || !cleared) return false;
    if (contacts > 5)
    {
        m_status = Status::InvalidData;
        return false;
    }
    if (contacts == 0)
        return true;

    const uint16_t x = (static_cast<uint16_t>(data[1]) << 4) | (data[3] >> 4);
    const uint16_t y = (static_cast<uint16_t>(data[2]) << 4) | (data[3] & 0x0F);
    return acceptPoint(point, x, y);
}

bool TouchController::readCst3530(TouchPoint &point)
{
    uint8_t data[9] = {};
    const bool received = readRegister(V2_CONTACT_DATA, data, sizeof(data));
    // Auch ungültige oder unvollständige Berichte quittieren, damit der Controller weiterliefert.
    const bool cleared = writeRegister(V2_END_READ);
    if (!received || !cleared) return false;
    const uint8_t contacts = data[3] & 0x0F;
    if (contacts > 5)
    {
        m_status = Status::InvalidData;
        return false;
    }
    if (!contacts || !(data[8] & 0xF0)) return true;
    const uint16_t x = data[4] | (static_cast<uint16_t>(data[7] & 0x0F) << 8);
    const uint16_t y = data[5] | (static_cast<uint16_t>(data[7] & 0xF0) << 4);
    return acceptPoint(point, x, y);
}

bool TouchController::acceptPoint(TouchPoint &point, uint16_t x, uint16_t y)
{
    if (x >= Picardio::DISPLAY_WIDTH || y >= Picardio::DISPLAY_HEIGHT)
    {
        m_status = Status::InvalidCoordinates;
        return false;
    }
    point = {x, y, true};
    return true;
}
