#include "PeripheralI2c.h"
#include "BoardPins.h"
#include <Wire.h>

bool PeripheralI2c::begin()
{
    Wire.setTimeOut(10);
    m_ready = Wire.begin(BoardPins::PERIPHERAL_SDA, BoardPins::PERIPHERAL_SCL, BoardPins::PERIPHERAL_I2C_HZ);
    return m_ready;
}

bool PeripheralI2c::read(uint8_t address, uint8_t reg, uint8_t *data, size_t length)
{
    if (!m_ready || !data || !length) return false;
    Wire.beginTransmission(address);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0 || Wire.requestFrom(address, length, true) != length) return false;
    for (size_t i = 0; i < length; ++i) data[i] = static_cast<uint8_t>(Wire.read());
    return true;
}

bool PeripheralI2c::write(uint8_t address, uint8_t reg, const uint8_t *data, size_t length)
{
    if (!m_ready || !data || !length) return false;
    Wire.beginTransmission(address);
    const bool copied = Wire.write(reg) == 1 && Wire.write(data, length) == length;
    const bool sent = Wire.endTransmission(true) == 0;
    return copied && sent;
}
