#ifndef PICARDIO_SD_PLAYER_SCREEN_H
#define PICARDIO_SD_PLAYER_SCREEN_H

#include "LcarsCanvas.h"
#include "I18n.h"
#include "SdController.h"
#include "TouchGesture.h"

/** @brief SD-Player und Dateibrowser auf dem gemeinsamen AA-Puffer, ohne eigene Kartenoperationen. */
class SdPlayerScreen
{
public:
    enum class Navigation : uint8_t { None, Controls, Handled };
    /** @brief Verknüpft vorhandene Zeichenmittel und den gemeinsamen SD-Bedienweg. */
    SdPlayerScreen(LcarsCanvas &canvas, SdController &controller, SdService &sd)
        : m_canvas(canvas), m_controller(controller), m_sd(sd) {}
    /** @brief Reserviert den Coverpuffer einmalig im PSRAM. Bei Platzmangel bleibt ein Platzhalter. */
    void begin();
    /** @brief Gibt den eigenen Coverpuffer frei. */
    ~SdPlayerScreen();
    SdPlayerScreen(const SdPlayerScreen &) = delete;
    SdPlayerScreen &operator=(const SdPlayerScreen &) = delete;
    /** @brief Öffnet die Playeransicht, die laufende Quelle bleibt unverändert. */
    void show(const RadioSnapshot &sound, Language language);
    /** @brief Übernimmt bestätigte RAM-Zustände und zeichnet nur geänderte Bereiche. */
    void refresh(const RadioSnapshot &sound, Language language);
    /** @brief Verarbeitet eine bereits abgeschlossene Tipp- oder Wischgeste. */
    Navigation touch(const TouchGesture::Event &event);
    /** @brief Zeichnet im SD-Player PLAY mit Wiederholung, unter SETUP weiterhin die kombinierte Play/Pause-Taste. */
    void transport(const RadioSnapshot &sound, bool repeatControls = false);

private:
    void draw();
    void header();
    void fileTools();
    void status();
    void info();
    void cover();
    void progress();
    void pause();
    /** @brief Zeichnet die Zufallstaste: aus dunkel mit hellem Symbol, an lila mit dunklem Symbol, ohne bereite Karte gedimmt. */
    void shuffleKey();
    void files();
    void footer();
    void openFiles();
    void page(int direction);
    UiText stateText() const;
    const char *label(UiText key) const { return I18n::text(key, m_language); }
    LcarsCanvas &m_canvas;
    SdController &m_controller;
    SdService &m_sd;
    RadioSnapshot m_sound;
    SdSnapshot m_card;
    SdBrowserSnapshot m_browser;
    SdCoverFrame m_cover;
    uint16_t *m_coverPixels = nullptr;
    SdController::FolderState m_folderState = SdController::FolderState::None;
    SdController::RepeatMode m_repeatMode = SdController::RepeatMode::Off;
    Language m_language = Language::German;
    bool m_files = false, m_force = true;
    bool m_shuffle = false; ///< Zuletzt gezeichneter Zufallszustand
    unsigned m_page = 0;
    size_t m_count = 0, m_current = 0;
    char m_selectedPath[256] = {};
};

#endif
