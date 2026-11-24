#ifndef PICARDIO_LCARS_THEME_H
#define PICARDIO_LCARS_THEME_H

#include "LcarsPalette.h"

/** @brief Gerätepalette zur visuellen Abstimmung der LCARS-Farben am LCD. */
namespace LcarsTheme
{
    using LcarsPalette::BACKGROUND;
    using LcarsPalette::TEXT;
    using LcarsPalette::BUTTON;
    using LcarsPalette::APRICOT;
    constexpr uint32_t PEACH = 0xFF9977;
    constexpr uint32_t ORANGE = 0xFF7733;
    constexpr uint32_t LILAC = 0xEE88BB;
    using LcarsPalette::BLUE;
    constexpr uint32_t ROSE = 0xFF4455;
    using LcarsPalette::DIM;
    using LcarsPalette::INACTIVE;
    using LcarsPalette::GREEN;
    using LcarsPalette::SD_REPEAT_ONE;
    using LcarsPalette::SD_REPEAT_ALL;
}

#endif
