#include "PicardioDisplay.h"

#include "BoardPins.h"
#include "Project.h"

PicardioDisplay::PicardioDisplay()
{
    auto bus = m_bus.config();
    bus.spi_host = SPI2_HOST;
    bus.spi_mode = 0;
    bus.freq_write = BoardPins::LCD_SPI_HZ;
    bus.pin_sclk = BoardPins::LCD_SCLK;
    bus.pin_mosi = BoardPins::LCD_MOSI;
    bus.pin_miso = -1;
    bus.pin_dc = BoardPins::LCD_DC;
    m_bus.config(bus);
    m_panel.setBus(&m_bus);

    auto panel = m_panel.config();
    panel.pin_cs = BoardPins::LCD_CS;
    panel.pin_rst = BoardPins::LCD_RST;
    panel.panel_width = panel.memory_width = Picardio::DISPLAY_WIDTH;
    panel.panel_height = panel.memory_height = Picardio::DISPLAY_HEIGHT;
    panel.offset_x = panel.offset_y = 0;
    panel.offset_rotation = 0;
    panel.readable = false;
    panel.invert = true;
    panel.rgb_order = false;
    m_panel.config(panel);

    auto light = m_light.config();
    light.pin_bl = BoardPins::LCD_BACKLIGHT;
    light.freq = 20000;
    light.pwm_channel = 1;
    light.invert = false;
    m_light.config(light);
    m_panel.setLight(&m_light);
    setPanel(&m_panel);
}
