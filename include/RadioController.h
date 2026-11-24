#ifndef PICARDIO_RADIO_CONTROLLER_H
#define PICARDIO_RADIO_CONTROLLER_H

#include "RadioService.h"
#include "StationService.h"

/** @brief Gemeinsamer Befehlsweg für Touch, USB und Web. Alle Aufrufe erfolgen in der Hauptschleife. */
class RadioController
{
public:
    enum class Action : uint8_t { Play, Stop, Quieter, Louder, Previous, Next, ToggleFavorite };
    /** @brief Verknüpft Senderdaten und Audioworker ohne eigene Wiedergabezugriffe. */
    RadioController(StationService &stations, RadioService &radio) : m_stations(stations), m_radio(radio) { m_radio.setStations(stations); }
    /** @brief Wendet eine Bedienaktion auf die gewählte Station beziehungsweise den Listenfilter an. */
    bool request(Action action);
    /** @brief Wählt einen belegten Sender und fordert dessen Wiedergabe an. */
    bool select(int index);
    /** @brief Ändert ausschließlich den Listenfilter, die Wiedergabe läuft unverändert weiter. */
    void setFavoritesOnly(bool enabled) { m_favoritesOnly = enabled; }
    /** @brief Aktiver Listenfilter, auch für Vorher und Weiter. */
    bool favoritesOnly() const { return m_favoritesOnly; }
    /** @brief Zuletzt angeforderter Sender, keine Aussage über tatsächliche Wiedergabe. */
    int selected() const { return m_stations.indexForIdentity(m_selectedIdentity); }
    /** @brief Stabile Auswahlkennung für verzögerte Webstatuskopien. */
    uint32_t selectedIdentity() const { return m_selectedIdentity; }
    /** @brief Übergibt eine explizite Favoritenänderung an den Senderworker. */
    bool setFavorite(int index, bool favorite) { return m_stations.setFavorite(index, favorite); }

private:
    StationService &m_stations;
    RadioService &m_radio;
    uint32_t m_selectedIdentity = 6;
    bool m_favoritesOnly = false;
};

#endif
