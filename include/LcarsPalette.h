#ifndef PICARDIO_LCARS_PALETTE_H
#define PICARDIO_LCARS_PALETTE_H

#include <cstdint>

/** @brief Unkorrigierte LCARS-Grundpalette für das Portal und die Gerätepalette. */
namespace LcarsPalette
{
    constexpr uint32_t BACKGROUND = 0x000000;
    constexpr uint32_t TEXT = 0xF5E7DB;
    constexpr uint32_t BUTTON = 0x212029;
    constexpr uint32_t APRICOT = 0xFFAA78;
    constexpr uint32_t PEACH = 0xFFCC99;
    constexpr uint32_t ORANGE = 0xFF9966;
    constexpr uint32_t LILAC = 0xCC99CC;
    constexpr uint32_t BLUE = 0x9999FF;
    constexpr uint32_t ROSE = 0xCC7777;
    constexpr uint32_t DIM = 0xBEA9BF;
    constexpr uint32_t INACTIVE = 0x302737;
    constexpr uint32_t GREEN = 0x99CC99;
    // Dunkle Grüntöne für Titel und Rottöne für Liste bleiben auf der hellen Play-Taste lesbar.
    constexpr uint32_t SD_REPEAT_ONE = 0x176B3B;
    constexpr uint32_t SD_REPEAT_ALL = 0xB3262C;
}

#endif
