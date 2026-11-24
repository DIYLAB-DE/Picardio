#include "TouchCst328.h"

#include <Arduino.h>
#include <Wire.h>

#include "BoardPins.h"
#include "Project.h"

namespace
{
    constexpr uint8_t ADDRESS = 0x1A;
    constexpr uint16_t INFO_MODE = 0xD101;
    constexpr uint16_t NORMAL_MODE = 0xD109;
    constexpr uint16_t INFO_REGISTER = 0xD1F4;
    constexpr uint16_t CONTACT_COUNT = 0xD005;
    constexpr uint16_t CONTACT_DATA = 0xD000;

    uint16_t littleEndian16(const uint8_t *data)
    {
        return static_cast<uint16_t>(data[0] | (data[1] << 8));
    }
}

bool TouchCst328::writeRegister(uint16_t reg, const uint8_t *data, size_t length)
{
    Wire1.beginTransmission(ADDRESS);
    Wire1.write(static_cast<uint8_t>(reg >> 8));
    Wire1.write(static_cast<uint8_t>(reg));
    if (length)
        Wire1.write(data, length);
    return Wire1.endTransmission(true) == 0;
}

bool TouchCst328::readRegister(uint16_t reg, uint8_t *data, size_t length)
{
    if (!writeRegister(reg))
        return false;
    if (Wire1.requestFrom(ADDRESS, length, true) != length)
        return false;
    for (size_t index = 0; index < length; ++index)
        data[index] = static_cast<uint8_t>(Wire1.read());
    return true;
}

bool TouchCst328::begin()
{
    m_ready = false;
    m_chipType = m_width = m_height = 0;
    m_errors = 0;
    Wire1.setTimeOut(10);
    if (!Wire1.begin(BoardPins::TOUCH_SDA, BoardPins::TOUCH_SCL, BoardPins::TOUCH_I2C_HZ))
        return false;
    pinMode(BoardPins::TOUCH_INT, INPUT);
    pinMode(BoardPins::TOUCH_RST, OUTPUT);
    digitalWrite(BoardPins::TOUCH_RST, HIGH);
    delay(50);
    digitalWrite(BoardPins::TOUCH_RST, LOW);
    delay(5);
    digitalWrite(BoardPins::TOUCH_RST, HIGH);
    delay(50);

    uint8_t info[24] = {};
    const bool entered = writeRegister(INFO_MODE);
    delay(10);
    const bool received = entered && readRegister(INFO_REGISTER, info, sizeof(info));
    const bool normal = writeRegister(NORMAL_MODE);
    if (!received || !normal || littleEndian16(info + 10) != 0xCACA)
        return false;

    m_width = littleEndian16(info + 4);
    m_height = littleEndian16(info + 6);
    m_chipType = littleEndian16(info + 14);
    m_ready = m_width == Picardio::DISPLAY_WIDTH && m_height == Picardio::DISPLAY_HEIGHT;
    return m_ready;
}

bool TouchCst328::read(TouchPoint &point)
{
    point = {};
    if (!m_ready)
        return false;

    uint8_t count = 0;
    uint8_t data[5] = {};
    bool ok = readRegister(CONTACT_COUNT, &count, 1);
    const uint8_t contacts = count & 0x0F;
    if (ok && contacts > 0 && contacts <= 5)
        ok = readRegister(CONTACT_DATA, data, sizeof(data));

    // Auch nach einem ungültigen Paket den Controller für das nächste freigeben.
    constexpr uint8_t clear = 0;
    const bool cleared = writeRegister(CONTACT_COUNT, &clear, 1);
    if (!ok || !cleared || contacts > 5)
    {
        ++m_errors;
        return false;
    }
    if (contacts == 0)
        return true;

    const uint16_t x = (static_cast<uint16_t>(data[1]) << 4) | (data[3] >> 4);
    const uint16_t y = (static_cast<uint16_t>(data[2]) << 4) | (data[3] & 0x0F);
    if (x >= Picardio::DISPLAY_WIDTH || y >= Picardio::DISPLAY_HEIGHT)
    {
        ++m_errors;
        return false;
    }
    point = {x, y, true};
    return true;
}
