#ifndef PICARDIO_UI_ASSETS_H
#define PICARDIO_UI_ASSETS_H

#include <cstddef>
#include <cstdint>

/** @brief Zur Entwicklungszeit erzeugte AA-Ressourcen, ohne Dateien auf SD oder Netzwerkzugriff. */
namespace UiAssets
{
    enum class Font : uint8_t { Label, Heading, Station, Small, Body, Clock, Count };
    enum class Icon : uint8_t { Play, Stop, Previous, Next, List, Star, StarOutline, Up, Down, Minus, Plus, Volume, Pause, Folder, Shuffle, Count };
    struct FontSource { const uint8_t *data; size_t size; };
    constexpr int ICON_SIZE = 24;
    constexpr int COVER_SYMBOL_SIZE = 48;
    extern const FontSource FONTS[static_cast<size_t>(Font::Count)];
    extern const uint8_t ICONS[static_cast<size_t>(Icon::Count)][ICON_SIZE * ICON_SIZE];
    extern const uint8_t COVER_SYMBOL[COVER_SYMBOL_SIZE * COVER_SYMBOL_SIZE];
}

#endif
