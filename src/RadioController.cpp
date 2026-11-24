#include "RadioController.h"

bool RadioController::select(int index)
{
    Station station;
    uint32_t identity = 0;
    if (!m_stations.getIdentified(index, station, identity) || !m_radio.start(station.url, identity, station.shortName))
        return false;
    m_selectedIdentity = identity;
    return true;
}

bool RadioController::request(Action action)
{
    switch (action)
    {
    case Action::Play: return select(selected());
    case Action::Stop: return m_radio.request(RadioService::Command::Stop);
    case Action::Quieter: return m_radio.request(RadioService::Command::Quieter);
    case Action::Louder: return m_radio.request(RadioService::Command::Louder);
    case Action::Previous:
    case Action::Next:
        return select(m_stations.adjacent(selected(), action == Action::Next ? 1 : -1, m_favoritesOnly));
    case Action::ToggleFavorite:
    {
        Station station;
        return m_stations.getStation(selected(), station) && setFavorite(selected(), !station.preset);
    }
    }
    return false;
}
