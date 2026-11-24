#ifndef PICARDIO_DISPLAY_H
#define PICARDIO_DISPLAY_H

#include <LovyanGFX.hpp>

/** @brief ST7789 mit SPI und PWM-Hintergrundbeleuchtung des 2,8-Zoll-Boards. */
class PicardioDisplay final : public lgfx::LGFX_Device
{
public:
    /** @brief Konfiguriert den Treiber, die Hardware startet erst mit init(). */
    PicardioDisplay();

private:
    lgfx::Bus_SPI m_bus;
    lgfx::Panel_ST7789 m_panel;
    lgfx::Light_PWM m_light;
};

#endif
