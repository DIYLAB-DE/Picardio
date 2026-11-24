#ifndef PICARDIO_RADIO_SCREEN_H
#define PICARDIO_RADIO_SCREEN_H

#include "I18n.h"
#include "LanguageService.h"
#include "LcarsCanvas.h"
#include "RadioController.h"
#include "TouchGesture.h"
#include "SdPlayerScreen.h"
#include "WifiService.h"
#include "HomeScreen.h"

/** @brief LCARS-Ansichten mit Hauptscreen und gemeinsamem Audio-Befehlsweg. */
class RadioScreen
{
public:
    /** @brief Verknüpft die Anzeige mit bestätigten Senderdaten und dem Controller. */
    RadioScreen(PicardioDisplay &display, RadioController &controller, StationService &stations, SdController &player, SdService &sd, LanguageService &language)
        : m_canvas(display), m_controller(controller), m_stations(stations), m_sdPlayer(player), m_sdScreen(m_canvas, player, sd), m_homeScreen(m_canvas), m_languageService(language) {}
    /** @brief Bereitet PSRAM-Puffer und AA-Fonts einmalig vor und zeichnet den Hauptscreen. */
    bool begin(bool touchReady);
    /** @brief Wertet Gesten ohne Datei-/Netzzugriff aus. true meldet genau einen Tastenton für eine bediente Fläche. */
    bool update(const TouchPoint &point, uint32_t now);
    /** @brief Übernimmt Dienstzustände und zeichnet ausschließlich betroffene Bereiche. */
    void refresh(const RadioSnapshot &radio, const StationSnapshot &stations, uint32_t now);
    /** @brief Übernimmt den vorhandenen WLAN-Snapshot und aktualisiert die Adresse unter SETUP. Kein Netzwerkzugriff. */
    void setNetwork(const WifiSnapshot &network);
    /** @brief Übernimmt ausschließlich kopierte Zeitdaten, ohne wartende Zeitabfrage. */
    void setTime(const TimeSnapshot &time) { m_time = time; }
    /** @brief Sperrt Drehungen bis zur vollständigen Auswertung der laufenden Berührung. */
    bool touchActive() const { return m_gesture.active(); }
    /** @brief Überträgt nach einer Displaydrehung den vorhandenen Bildstand ohne Navigationsänderung. */
    void present() { m_canvas.flush(LcarsLayout::SCREEN); }
    /** @brief Holt einen einmaligen Geräteauftrag für den WLAN-Worker, +1 startet und -1 beendet. */
    int takeWifiSetupRequest() { const int request = m_wifiRequest; m_wifiRequest = 0; return request; }
    /** @brief Aktuelle, vom gemeinsamen Sprachdienst bestätigte Sprache. */
    Language language() const { return m_language; }
    /** @brief Liefert den UI-Puffer für Bildschirmkopien in der Hauptschleife. Die aktive WLAN-Einrichtungsansicht bleibt gesperrt. */
    const void *frameBuffer() { return m_view == View::Wifi && m_network.setupActive ? nullptr : m_canvas.surface().getBuffer(); }

private:
    enum class View : uint8_t { Home, Radio, Stations, Controls, Sd, Wifi };
    HomeSource homeSource() const;
    void draw();
    void drawHeader();
    void drawRail();
    void drawListTools();
    bool navigate(const TouchPoint &point);
    void drawStation();
    void drawStatus();
    void drawMetadata();
    void drawMeters();
    void drawTransport();
    void drawBrowse();
    void drawList();
    void drawLive();
    void drawControls();
    void drawVolume();
    void drawNetwork();
    void drawWifi();
    void drawWifiTimer();
    void button(const LcarsLayout::Rect &rect, UiAssets::Icon icon, uint32_t background, uint32_t color);
    void openList();
    void page(int direction);
    bool activate(const TouchPoint &point);
    void command(RadioController::Action action);
    void pending();
    bool active() const;
    UiText stateText() const;
    UiText feedback() const;
    const char *label(UiText key) const { return I18n::text(key, m_language); }
    LcarsCanvas m_canvas;
    RadioController &m_controller;
    StationService &m_stations;
    SdController &m_sdPlayer;
    SdPlayerScreen m_sdScreen;
    HomeScreen m_homeScreen;
    TouchGesture m_gesture;
    LanguageService &m_languageService;
    LanguageSnapshot::State m_languageState = LanguageSnapshot::State::Loading;
    Language m_language = Language::German;
    View m_view = View::Home;
    RadioSnapshot m_radio;
    StationSnapshot m_stationStatus;
    WifiSnapshot m_network;
    TimeSnapshot m_time;
    int m_wifiRequest = 0;
    bool m_autoSetupShown = false;
    bool m_touchReady = false;
    bool m_controlsFromSd = false;
    bool m_sdLoading = false;
    bool m_filter = false;
    bool m_saveVisible = false;
    int m_selected = -1;
    uint8_t m_page = 0;
    uint8_t m_levels[2] = {};
    uint32_t m_saveUntil = 0;
    uint32_t m_now = 0;
};

#endif
