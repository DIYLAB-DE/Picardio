#include "StationService.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cstdlib>
#include <cstring>
#include <new>
#include <freertos/task.h>

bool StationService::begin()
{
    if (m_requests || m_status)
        return false;
    m_pending = static_cast<Station *>(heap_caps_malloc(MAX_STATIONS * sizeof(Station), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!m_pending) return false;
    new (m_pending) Station[MAX_STATIONS]{};
    m_requests = xQueueCreate(1, sizeof(Request));
    m_status = xQueueCreate(1, sizeof(StationSnapshot));
    if (m_requests && m_status && xTaskCreatePinnedToCore(task, "picardio-stations", 8192, this, 1, nullptr, 0) == pdPASS)
        return true;
    if (m_requests)
        vQueueDelete(m_requests);
    if (m_status)
        vQueueDelete(m_status);
    free(m_pending);
    m_pending = nullptr;
    m_requests = m_status = nullptr;
    return false;
}

bool StationService::setFavorite(int index, bool favorite)
{
    Station station;
    if (!getStation(index, station))
        return false;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true))
        return false;
    Request request;
    request.index = index;
    request.favorite = favorite;
    if (xQueueSend(m_requests, &request, 0) == pdPASS)
        return true;
    m_busy.store(false);
    return false;
}

StationService::EditResult StationService::edit(int index, uint32_t revision, const StationEdit &value, uint32_t &id)
{
    id = 0;
    if (!m_ready.load() || !value.valid() || index < 0 || index >= MAX_STATIONS) return EditResult::Invalid;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return EditResult::Busy;
    StationSnapshot current;
    Station station;
    EditResult result = EditResult::Changed;
    if (xQueuePeek(m_status, &current, 0) == pdPASS && current.revision == revision && m_manager.getStation(index, station))
    {
        Request request;
        request.index = index;
        request.edit = value;
        if (++m_nextEditId == 0) ++m_nextEditId;
        request.editId = m_nextEditId;
        if (xQueueSend(m_requests, &request, 0) == pdPASS)
        {
            id = request.editId;
            return EditResult::Accepted;
        }
        result = EditResult::Busy;
    }
    m_busy.store(false);
    return result;
}

StationSnapshot StationService::snapshot() const
{
    StationSnapshot result;
    if (!m_status)
        result.state = StationSnapshot::State::Unavailable;
    else
        xQueuePeek(m_status, &result, 0);
    if (m_busy.load())
        result.save = StationSnapshot::Save::Saving;
    return result;
}

bool StationService::getStation(int index, Station &out) const
{
    return m_ready.load() && m_manager.getStation(index, out);
}

size_t StationService::list(bool favoritesOnly, int (&indices)[MAX_STATIONS]) const
{
    return m_ready.load() ? m_manager.list(favoritesOnly, indices) : 0;
}

int StationService::adjacent(int current, int direction, bool favoritesOnly) const
{
    return m_ready.load() ? m_manager.adjacent(current, direction, favoritesOnly) : -1;
}

void StationService::task(void *context)
{
    static_cast<StationService *>(context)->run();
    vTaskDelete(nullptr);
}

void StationService::run()
{
    StationSnapshot status;
    const bool loaded = m_manager.loadStations();
    status.state = loaded ? StationSnapshot::State::Ready : StationSnapshot::State::Unavailable;
    m_ready.store(loaded);
    const auto publish = [&]()
    {
        int indices[MAX_STATIONS];
        status.count = m_manager.list(false, indices);
        status.favorites = m_manager.list(true, indices);
        status.sequence = m_manager.sequence();
        status.persisted = m_manager.persisted();
        ++status.revision;
        xQueueOverwrite(m_status, &status);
        Serial.printf("STATIONS state=%u count=%u favorites=%u saved=%u sequence=%lu result=%u\n",
                      static_cast<unsigned>(status.state), status.count, status.favorites, status.persisted,
                      static_cast<unsigned long>(status.sequence), static_cast<unsigned>(status.save));
    };
    publish();
    if (!loaded)
        return;
    for (;;)
    {
        Request request;
        if (xQueueReceive(m_requests, &request, portMAX_DELAY) != pdPASS)
            continue;
        const bool saved = request.listId ? m_manager.saveList(m_pending, request.reorder ? request.order : nullptr) : request.editId ? m_manager.saveEdit(request.index, request.edit) : m_manager.saveFavorite(request.index, request.favorite);
        status.save = saved ? StationSnapshot::Save::Saved : StationSnapshot::Save::Error;
        status.lastWasEdit = request.editId != 0 || request.listId != 0;
        if (request.editId)
        {
            status.editId = request.editId;
            status.editSave = status.save;
        }
        if (request.listId) { status.listId = request.listId; status.listSave = status.save; }
        publish();
        m_busy.store(false);
    }
}

StationService::EditResult StationService::replace(uint32_t revision, const Station *values, const uint8_t *order, uint32_t &id)
{
    id = 0;
    if (!m_ready.load() || (!values && !order)) return EditResult::Invalid;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return EditResult::Busy;
    const auto release = [&](EditResult result) { m_busy.store(false); return result; };
    StationSnapshot current;
    if (xQueuePeek(m_status, &current, 0) != pdPASS || current.revision != revision) return release(EditResult::Changed);
    Request request;
    if (order)
    {
        bool seen[MAX_STATIONS]{};
        for (int i = 0; i < MAX_STATIONS; ++i)
        {
            if (order[i] >= MAX_STATIONS || seen[order[i]]) return release(EditResult::Invalid);
            seen[order[i]] = true;
            request.order[i] = order[i];
            m_pending[i] = Station{};
            m_manager.getStation(order[i], m_pending[i]);
        }
        request.reorder = true;
    }
    else
    {
        for (int i = 0; i < MAX_STATIONS; ++i)
        {
            const auto &s = values[i];
            StationEdit value;
            std::memcpy(value.shortName, s.shortName, sizeof(value.shortName));
            std::memcpy(value.name, s.name, sizeof(value.name));
            std::memcpy(value.url, s.url, sizeof(value.url));
            if (s.url[0] ? !value.valid() : s.shortName[0] || s.name[0] || s.preset) return release(EditResult::Invalid);
        }
        std::memcpy(m_pending, values, MAX_STATIONS * sizeof(Station));
    }
    if (++m_nextListId == 0) ++m_nextListId;
    request.listId = m_nextListId;
    if (xQueueSend(m_requests, &request, 0) != pdPASS) return release(EditResult::Busy);
    id = request.listId;
    return EditResult::Accepted;
}

bool StationService::copyAll(Station *out, uint32_t &revision) const
{
    const auto before = snapshot();
    if (before.state != StationSnapshot::State::Ready || before.save == StationSnapshot::Save::Saving || !m_manager.copyAll(out)) return false;
    const auto after = snapshot();
    if (before.revision != after.revision || after.save == StationSnapshot::Save::Saving) return false;
    revision = before.revision;
    return true;
}
