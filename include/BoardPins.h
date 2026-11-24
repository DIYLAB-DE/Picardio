#ifndef PICARDIO_BOARD_PINS_H
#define PICARDIO_BOARD_PINS_H

#include <cstdint>

/** @brief Pinbelegung laut Waveshare-Beispielen, siehe docs/Geräte-und-Anschlüsse.md. */
namespace BoardPins
{
    constexpr int LCD_MOSI = 45;
    constexpr int LCD_SCLK = 40;
    constexpr int LCD_CS = 42;
    constexpr int LCD_DC = 41;
    constexpr int LCD_RST = 39;
    constexpr int LCD_BACKLIGHT = 5;
    constexpr uint32_t LCD_SPI_HZ = 40000000;

    constexpr int TOUCH_SDA = 1;
    constexpr int TOUCH_SCL = 3;
    constexpr int TOUCH_RST = 2;
    constexpr int TOUCH_INT = 4;
    constexpr uint32_t TOUCH_I2C_HZ = 400000;

    constexpr int PERIPHERAL_SDA = 11;
    constexpr int PERIPHERAL_SCL = 10;
    constexpr uint32_t PERIPHERAL_I2C_HZ = 100000;

    constexpr int AUDIO_BCLK = 48;
    constexpr int AUDIO_WS = 38;
    constexpr int AUDIO_DOUT = 47;

    constexpr int SD_CLK = 14;
    constexpr int SD_CMD = 17;
    constexpr int SD_D0 = 16;
    constexpr int SD_D3 = 21; ///< Im 1-Bit-Modus vor dem Start auf High halten
    constexpr int SD_FREQUENCY_KHZ = 20000;
}

#endif
