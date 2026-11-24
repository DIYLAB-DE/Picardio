#include "RadioService.h"
#include "StationService.h"

RadioSnapshot RadioService::snapshot() const
{
    RadioSnapshot result;
    if (!m_status)
        result.state = RadioSnapshot::State::Unavailable;
    else
    {
        xQueuePeek(m_status, &result, 0);
        const uint32_t requested = m_generation.load();
        if (result.state != RadioSnapshot::State::Unavailable && result.generation != requested)
        {
            result = RadioSnapshot{};
            result.state = RadioSnapshot::State::Changing;
            result.source = m_requestedSource.load();
            result.generation = requested;
            result.volume = m_volume.value();
        }
    }
    if (m_stations && result.source == RadioSnapshot::Source::Radio)
    {
        result.stationIndex = m_stations->indexForStream(result.stationIdentity, result.stationUrl);
        result.playingStationIndex = result.state == RadioSnapshot::State::Playing ? result.stationIndex : -1;
    }
    return result;
}
