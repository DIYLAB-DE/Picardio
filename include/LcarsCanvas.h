#ifndef PICARDIO_LCARS_CANVAS_H
#define PICARDIO_LCARS_CANVAS_H

#include "PicardioDisplay.h"
#include "LcarsLayout.h"
#include "UiAssets.h"
#include "I18n.h"

/** @brief AA-Zeichnen in einen einmaligen PSRAM-Sprite, Fonts werden nur beim Start geladen. */
class LcarsCanvas
{
public:
    enum class Section : uint8_t { Home, Radio, Sd, Controls };
    enum class Corner : uint8_t { TopLeft, TopRight, BottomLeft };
    /** @brief Bindet den Ausgabepuffer an das bereits initialisierte Display. */
    explicit LcarsCanvas(PicardioDisplay &display) : m_display(display), m_sprite(&display) {}
    /** @brief Legt den 240-x-320-Puffer an und lädt alle eingebetteten VLW-Schriften. */
    bool begin();
    /** @brief Zeichnet den gemeinsamen LCARS-Grundrahmen in den Puffer, ohne Displaytransfer. */
    void frame();
    /** @brief Gemeinsame leicht gerundete Symboltaste in nativer Größe, die Rechteckfläche wird vorher mit BACKGROUND gelöscht. */
    void button(const LcarsLayout::Rect &rect, UiAssets::Icon icon, uint32_t background, uint32_t color);
    /** @brief Markiert die aktuelle Menüansicht orange mit runder Ecke oben rechts, andere Einträge bleiben rechteckig. */
    void navigation(const LcarsLayout::Rect &rect, bool active, uint32_t idleColor);
    /** @brief Zeichnet START, RADIO, SD und SETUP in allen Ansichten an denselben Stellen. */
    void mainNavigation(Section active, Language language);
    /** @brief Zeichnet Blättertasten und Seitenstatus ausschließlich im Listeninhalt. */
    void pager(unsigned page, unsigned pages, const char *status);
    /** @brief Zugriff auf die unveränderten LovyanGFX-Zeichenfunktionen des RAM-Puffers. */
    lgfx::LGFX_Sprite &surface() { return m_sprite; }
    /** @brief Überträgt ausschließlich den angegebenen geänderten Bereich auf das Display. */
    void flush(const LcarsLayout::Rect &rect);
    /** @brief Füllt genau eine gerundete LCARS-Ecke mit AA, alle anderen Ecken bleiben gerade. */
    void corner(const LcarsLayout::Rect &rect, int radius, Corner corner, uint32_t color);
    /** @brief Zeichnet ein vorberechnetes Graustufensymbol in nativen 24 Pixeln. */
    void icon(UiAssets::Icon icon, int x, int y, uint32_t color, uint32_t background);
    /** @brief Zeichnet den vorberechneten Cover-Platzhalter mit Musiknote und Equalizer in nativen 48 Pixeln. */
    void coverSymbol(int x, int y);
    /** @brief Zeichnet Schrift mit nativen AA-Glyphen, ohne Skalierung. */
    void text(const char *value, UiAssets::Font font, int x, int y, uint32_t color,
              lgfx::textdatum_t datum = lgfx::textdatum_t::top_left);
    /** @brief Misst in derselben vorbereiteten Schrift wie beim Zeichnen. */
    int width(const char *value, UiAssets::Font font);
    /** @brief Kürzt einen UTF-8-Text mit Auslassungszeichen auf eine Pixelbreite. */
    void fit(const char *value, char (&output)[160], UiAssets::Font font, int maxWidth);
    /** @brief Bricht Metadaten möglichst an Wortgrenzen in zwei Zeilen um, Überhang erhält Auslassungszeichen. */
    void wrap(const char *value, char (&first)[160], char (&second)[160], UiAssets::Font font, int maxWidth);

private:
    PicardioDisplay &m_display;
    lgfx::LGFX_Sprite m_sprite;
    lgfx::PointerWrapper m_sources[static_cast<size_t>(UiAssets::Font::Count)];
    lgfx::VLWfont m_fonts[static_cast<size_t>(UiAssets::Font::Count)];
};

#endif
