#include "LcarsCanvas.h"

#include "StringUtils.h"
#include "LcarsTheme.h"
#include <cstring>
#include <esp_memory_utils.h>

namespace
{
    size_t previousCharacter(const char *text, size_t length)
    {
        if (!length) return 0;
        --length;
        while (length && (static_cast<uint8_t>(text[length]) & 0xC0) == 0x80) --length;
        return length;
    }
}

bool LcarsCanvas::begin()
{
    m_sprite.setPsram(true);
    m_sprite.setColorDepth(16);
    void *buffer = m_sprite.createSprite(240, 320);
    if (!buffer || !esp_ptr_external_ram(buffer))
    {
        m_sprite.deleteSprite();
        return false;
    }
    for (size_t i = 0; i < static_cast<size_t>(UiAssets::Font::Count); ++i)
    {
        m_sources[i].set(UiAssets::FONTS[i].data, UiAssets::FONTS[i].size);
        if (!m_fonts[i].loadFont(&m_sources[i]))
        {
            for (auto &font : m_fonts) font.unloadFont();
            m_sprite.deleteSprite();
            return false;
        }
    }
    return true;
}

void LcarsCanvas::flush(const LcarsLayout::Rect &rect)
{
    m_display.setClipRect(rect.x, rect.y, rect.w, rect.h);
    m_sprite.pushSprite(0, 0);
    m_display.clearClipRect();
}

void LcarsCanvas::frame()
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    m_sprite.fillScreen(BACKGROUND);
    corner(FRAME_CORNER, 36, Corner::TopLeft, PEACH);
    corner(FRAME_CUTOUT, 22, Corner::TopLeft, BACKGROUND);
    const uint32_t colors[] = {BLUE, LILAC};
    for (unsigned i = 0; i < 2; ++i)
    {
        const auto &rect = FRAME_TOP[i];
        m_sprite.fillRect(rect.x, rect.y, rect.w, rect.h, colors[i]);
    }
    const auto &cap = FRAME_TOP[2];
    const int radius = cap.h / 2;
    m_sprite.fillSmoothRoundRect(cap.x, cap.y, cap.w, cap.h, radius, ORANGE);
    m_sprite.fillRect(cap.x, cap.y, cap.w - radius, cap.h, ORANGE);
}

void LcarsCanvas::button(const LcarsLayout::Rect &rect, UiAssets::Icon symbol, uint32_t background, uint32_t color)
{
    // Die AA-Ecken mischen mit dem vorhandenen Pixel. Ohne Löschen bliebe beim Farbwechsel ein Rand der vorigen Tastenfarbe stehen.
    m_sprite.fillRect(rect.x, rect.y, rect.w, rect.h, LcarsTheme::BACKGROUND);
    m_sprite.fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, LcarsLayout::ELEMENT_RADIUS, background);
    icon(symbol, rect.x + (rect.w - UiAssets::ICON_SIZE) / 2, rect.y + (rect.h - UiAssets::ICON_SIZE) / 2, color, background);
}

void LcarsCanvas::navigation(const LcarsLayout::Rect &rect, bool active, uint32_t idleColor)
{
    m_sprite.fillRect(rect.x, rect.y, rect.w, rect.h, LcarsTheme::BACKGROUND);
    if (active) corner(rect, LcarsLayout::NAV_ACTIVE_RADIUS, Corner::TopRight, LcarsTheme::ORANGE);
    else m_sprite.fillRect(rect.x, rect.y, rect.w, rect.h, idleColor);
}

void LcarsCanvas::corner(const LcarsLayout::Rect &rect, int radius, Corner corner, uint32_t color)
{
    const bool right = corner == Corner::TopRight;
    const bool bottom = corner == Corner::BottomLeft;
    const int circleX = right ? rect.x + rect.w - radius - 1 : rect.x + radius;
    const int circleY = bottom ? rect.y + rect.h - radius - 1 : rect.y + radius;
    m_sprite.fillRect(right ? rect.x : rect.x + radius, rect.y, rect.w - radius, rect.h, color);
    m_sprite.fillRect(rect.x, bottom ? rect.y : rect.y + radius, rect.w, rect.h - radius, color);
    m_sprite.setClipRect(right ? rect.x + rect.w - radius : rect.x, bottom ? rect.y + rect.h - radius : rect.y, radius, radius);
    m_sprite.fillSmoothCircle(circleX, circleY, radius, color);
    m_sprite.clearClipRect();
}

void LcarsCanvas::icon(UiAssets::Icon icon, int x, int y, uint32_t color, uint32_t background)
{
    m_sprite.pushGrayscaleImage(x, y, UiAssets::ICON_SIZE, UiAssets::ICON_SIZE,
                               UiAssets::ICONS[static_cast<size_t>(icon)], lgfx::color_depth_t::grayscale_8bit, color, background);
}

void LcarsCanvas::text(const char *value, UiAssets::Font font, int x, int y, uint32_t color, lgfx::textdatum_t datum)
{
    m_sprite.setTextDatum(datum);
    // Transparente AA-Glyphen erhalten Rundungen und überlappende Zeichen auf dem lesbaren Sprite.
    m_sprite.setTextColor(color);
    m_sprite.setFont(&m_fonts[static_cast<size_t>(font)]);
    m_sprite.drawString(value, x, y);
}

void LcarsCanvas::coverSymbol(int x, int y)
{
    m_sprite.pushGrayscaleImage(x, y, UiAssets::COVER_SYMBOL_SIZE, UiAssets::COVER_SYMBOL_SIZE,
                               UiAssets::COVER_SYMBOL, lgfx::color_depth_t::grayscale_8bit, LcarsTheme::APRICOT, LcarsTheme::BUTTON);
}

int LcarsCanvas::width(const char *value, UiAssets::Font font)
{
    m_sprite.setFont(&m_fonts[static_cast<size_t>(font)]);
    return m_sprite.textWidth(value);
}

void LcarsCanvas::fit(const char *value, char (&output)[160], UiAssets::Font font, int maxWidth)
{
    stringutils::safeCopyUtf8(output, value);
    if (width(output, font) <= maxWidth) return;
    size_t length = strlen(output);
    const int ellipsis = width("…", font);
    do
    {
        length = previousCharacter(output, length);
        output[length] = '\0';
    } while (length && (length + sizeof("…") > sizeof(output) || width(output, font) + ellipsis > maxWidth));
    stringutils::safeCopy(output + length, sizeof(output) - length, "…");
}

void LcarsCanvas::wrap(const char *value, char (&first)[160], char (&second)[160], UiAssets::Font font, int maxWidth)
{
    stringutils::safeCopyUtf8(first, value);
    second[0] = '\0';
    if (width(first, font) <= maxWidth) return;
    size_t length = strlen(first);
    while (length && width(first, font) > maxWidth)
    {
        length = previousCharacter(first, length);
        first[length] = '\0';
    }
    size_t split = length;
    for (size_t i = length; i > length / 2; --i)
        if (first[i - 1] == ' ')
        {
            split = i - 1;
            break;
        }
    first[split] = '\0';
    while (value[split] == ' ') ++split;
    fit(value + split, second, font, maxWidth);
}
