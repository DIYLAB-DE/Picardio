// Teilimport aus RetroRadioCrowPanel10, GPL-3.0. Herkunft und Anpassungen in docs/LIZENZEN.md.
#include "StationManager.h"
#include "StationEdit.h"
#include "StationsDefault.h"
#include "StringUtils.h"

#include <esp_partition.h>
#include <esp_heap_caps.h>
#include <cstdlib>
#include <cstring>
#include <new>

namespace
{
    constexpr auto SUBTYPE = static_cast<esp_partition_subtype_t>(0x80);
    constexpr size_t RECORDS_SIZE = MAX_STATIONS * sizeof(StationRecord);
    struct StoredList
    {
        bool valid = false;
        bool readError = false;
        uint32_t slot = 0;
        StationsSlotHeader header = {};
    };

    uint32_t crc32(const void *data, size_t length)
    {
        const auto *bytes = static_cast<const uint8_t *>(data);
        uint32_t crc = 0xFFFFFFFF;
        for (size_t i = 0; i < length; ++i)
        {
            crc ^= bytes[i];
            for (int bit = 0; bit < 8; ++bit)
                crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320 : crc >> 1;
        }
        return ~crc;
    }

    bool validRecord(const StationRecord &record)
    {
        if (!memchr(record.shortName, 0, sizeof(record.shortName)) || !memchr(record.name, 0, sizeof(record.name)) ||
            !memchr(record.url, 0, sizeof(record.url)) || record.preset > 1)
            return false;
        if (!record.url[0])
            return !record.preset;
        return record.shortName[0] && record.name[0] &&
               ((!strncmp(record.url, "http://", 7) && record.url[7]) || (!strncmp(record.url, "https://", 8) && record.url[8]));
    }

    bool readSlot(const esp_partition_t *part, uint32_t slot, StationRecord *records, StoredList &list)
    {
        list = StoredList{};
        const uint32_t offset = slot * STATIONS_SLOT_SIZE;
        StationsSlotHeader header;
        if (part->size < offset + STATIONS_SLOT_SIZE)
            return false;
        if (esp_partition_read(part, offset, &header, sizeof(header)) != ESP_OK)
        {
            list.readError = true;
            return false;
        }
        if (header.magic != STATIONS_MAGIC || header.version != STATIONS_FORMAT_VERSION || header.count > MAX_STATIONS ||
            header.length != header.count * sizeof(StationRecord) || header.headerCrc != crc32(&header, offsetof(StationsSlotHeader, headerCrc)))
            return false;
        if (header.length && esp_partition_read(part, offset + sizeof(header), records, header.length) != ESP_OK)
        {
            list.readError = true;
            return false;
        }
        if (crc32(records, header.length) != header.dataCrc)
            return false;
        for (size_t i = 0; i < header.count; ++i)
            if (!validRecord(records[i]))
                return false;
        list.valid = true;
        list.slot = slot;
        list.header = header;
        return true;
    }

    StoredList findCurrent(const esp_partition_t *part, StationRecord *records)
    {
        StoredList current;
        bool readError = false;
        for (uint32_t slot = 0; slot < STATIONS_SLOT_COUNT; ++slot)
        {
            StoredList candidate;
            if (readSlot(part, slot, records, candidate) &&
                (!current.valid || static_cast<int32_t>(candidate.header.sequence - current.header.sequence) > 0))
                current = candidate;
            readError |= candidate.readError;
        }
        current.readError = readError;
        return current;
    }
}

StationManager::~StationManager()
{
    free(m_stations);
    free(m_records);
}

bool StationManager::loadStations()
{
    if (!m_stations)
    {
        void *memory = heap_caps_malloc(MAX_STATIONS * sizeof(Station), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (memory)
            m_stations = new (memory) Station[MAX_STATIONS]{};
    }
    if (!m_records)
        m_records = static_cast<StationRecord *>(heap_caps_malloc(RECORDS_SIZE, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (!m_stations || !m_records)
        return false;
    const auto *part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, SUBTYPE, "stations");
    StoredList current;
    if (part)
    {
        current = findCurrent(part, m_records);
        if (current.valid && !readSlot(part, current.slot, m_records, current))
            current = StoredList{};
    }
    m_persisted = current.valid;
    m_sequence = current.header.sequence;
    if (current.valid)
        install(m_records, current.header.count);
    else
        loadDefaults();
    for (int i = 0; i < MAX_STATIONS; ++i) m_identities[i] = i + 1;
    return true;
}

void StationManager::install(const StationRecord *records, size_t count)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        m_stations[i] = Station{};
        if (static_cast<size_t>(i) >= count)
            continue;
        stringutils::safeCopyUtf8(m_stations[i].shortName, records[i].shortName);
        stringutils::safeCopyUtf8(m_stations[i].name, records[i].name);
        stringutils::safeCopy(m_stations[i].url, sizeof(m_stations[i].url), records[i].url);
        m_stations[i].preset = records[i].preset != 0;
    }
}

void StationManager::loadDefaults()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        m_stations[i] = Station{};
        if (i >= DEFAULT_STATION_COUNT)
            continue;
        stringutils::safeCopyUtf8(m_stations[i].shortName, DEFAULT_STATIONS[i].shortName);
        stringutils::safeCopyUtf8(m_stations[i].name, DEFAULT_STATIONS[i].name);
        stringutils::safeCopy(m_stations[i].url, sizeof(m_stations[i].url), DEFAULT_STATIONS[i].url);
        m_stations[i].preset = DEFAULT_STATIONS[i].preset;
    }
}

bool StationManager::saveFavorite(int index, bool favorite)
{
    Station station;
    if (!m_records || !getStation(index, station))
        return false;
    if (station.preset == favorite)
        return true;
    station.preset = favorite;
    return saveStation(index, station);
}

bool StationManager::saveEdit(int index, const StationEdit &edit)
{
    Station station;
    if (!m_records || !edit.valid() || !getStation(index, station))
        return false;
    std::memcpy(station.shortName, edit.shortName, sizeof(station.shortName));
    std::memcpy(station.name, edit.name, sizeof(station.name));
    std::memcpy(station.url, edit.url, sizeof(station.url));
    return saveStation(index, station);
}

bool StationManager::saveStation(int index, const Station &station)
{
    return saveRecords(nullptr, index, &station, nullptr);
}

bool StationManager::saveList(const Station *stations, const uint8_t *order)
{
    if (!stations || !m_records || !m_stations) return false;
    bool seen[MAX_STATIONS]{};
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        const Station &s = stations[i];
        if (s.url[0])
        {
            StationEdit value;
            std::memcpy(value.shortName, s.shortName, sizeof(value.shortName));
            std::memcpy(value.name, s.name, sizeof(value.name));
            std::memcpy(value.url, s.url, sizeof(value.url));
            if (!value.valid()) return false;
        }
        else if (s.shortName[0] || s.name[0] || s.preset) return false;
        if (order)
        {
            if (order[i] >= MAX_STATIONS || seen[order[i]]) return false;
            seen[order[i]] = true;
            std::lock_guard<std::mutex> lock(m_mutex);
            const auto &old = m_stations[order[i]];
            if (std::strcmp(s.shortName, old.shortName) || std::strcmp(s.name, old.name) ||
                std::strcmp(s.url, old.url) || s.preset != old.preset) return false;
        }
    }
    return saveRecords(stations, -1, nullptr, order);
}

bool StationManager::saveRecords(const Station *stations, int index, const Station *single, const uint8_t *order)
{
    const auto *part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, SUBTYPE, "stations");
    if (!part || part->size < STATIONS_SLOT_SIZE * STATIONS_SLOT_COUNT)
        return false;
    const StoredList current = findCurrent(part, m_records);
    if (current.readError)
        return false;
    const uint32_t slot = current.valid && current.slot == 0 ? 1 : 0;
    memset(m_records, 0, RECORDS_SIZE);
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        for (int i = 0; i < MAX_STATIONS; ++i)
        {
            const auto &value = stations ? stations[i] : i == index ? *single : m_stations[i];
            stringutils::safeCopyUtf8(m_records[i].shortName, value.shortName);
            stringutils::safeCopyUtf8(m_records[i].name, value.name);
            stringutils::safeCopy(m_records[i].url, sizeof(m_records[i].url), value.url);
            m_records[i].preset = value.preset ? 1 : 0;
        }
    }
    StationsSlotHeader header{};
    header.magic = STATIONS_MAGIC;
    header.version = STATIONS_FORMAT_VERSION;
    header.count = MAX_STATIONS;
    header.sequence = current.valid ? current.header.sequence + 1 : 1;
    header.length = RECORDS_SIZE;
    header.dataCrc = crc32(m_records, header.length);
    header.headerCrc = crc32(&header, offsetof(StationsSlotHeader, headerCrc));
    const uint32_t offset = slot * STATIONS_SLOT_SIZE;
    // Der bisherige Platz bleibt gültig. Erst der zuletzt geschriebene Kopf aktiviert den neuen Stand.
    esp_err_t error = esp_partition_erase_range(part, offset, STATIONS_SLOT_SIZE);
    if (error == ESP_OK)
        error = esp_partition_write(part, offset + sizeof(header), m_records, header.length);
    if (error == ESP_OK)
        error = esp_partition_write(part, offset, &header, sizeof(header));
    StoredList written;
    if (error != ESP_OK || !readSlot(part, slot, m_records, written) || written.header.sequence != header.sequence || written.header.dataCrc != header.dataCrc)
    {
        // Ein nicht bestätigter Kandidat darf bei einem Neustart nicht den alten Stand ersetzen.
        esp_partition_erase_range(part, offset, STATIONS_SLOT_SIZE);
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        uint32_t identities[MAX_STATIONS]{};
        for (int i = 0; i < MAX_STATIONS; ++i)
        {
            if (order) identities[i] = m_identities[order[i]];
            else if (!stations) identities[i] = m_identities[i];
            else if (m_records[i].url[0])
            {
                int oldIndex = -1, oldMatches = 0, newMatches = 0;
                for (int j = 0; j < MAX_STATIONS; ++j)
                {
                    if (!std::strcmp(m_records[i].url, m_stations[j].url)) { oldIndex = j; ++oldMatches; }
                    if (!std::strcmp(m_records[i].url, m_records[j].url)) ++newMatches;
                }
                if (oldMatches == 1 && newMatches == 1) identities[i] = m_identities[oldIndex];
            }
            if (!identities[i]) { if (++m_nextIdentity == 0) ++m_nextIdentity; identities[i] = m_nextIdentity; }
        }
        for (int i = 0; i < MAX_STATIONS; ++i)
        {
            std::memcpy(m_stations[i].shortName, m_records[i].shortName, STATION_SHORTNAME_SIZE);
            std::memcpy(m_stations[i].name, m_records[i].name, STATION_NAME_SIZE);
            std::memcpy(m_stations[i].url, m_records[i].url, STATION_URL_SIZE);
            m_stations[i].preset = m_records[i].preset != 0;
            m_identities[i] = identities[i];
        }
    }
    m_sequence = written.header.sequence;
    m_persisted = true;
    return true;
}

bool StationManager::getStation(int index, Station &out) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_stations || index < 0 || index >= MAX_STATIONS || !m_stations[index].url[0])
        return false;
    out = m_stations[index];
    return true;
}

size_t StationManager::list(bool favoritesOnly, int (&indices)[MAX_STATIONS]) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    size_t count = 0;
    if (m_stations)
        for (int i = 0; i < MAX_STATIONS; ++i)
            if (m_stations[i].url[0] && (!favoritesOnly || m_stations[i].preset))
                indices[count++] = i;
    return count;
}

int StationManager::adjacent(int current, int direction, bool favoritesOnly) const
{
    if (direction != -1 && direction != 1)
        return -1;
    int indices[MAX_STATIONS];
    const size_t count = list(favoritesOnly, indices);
    if (!count)
        return -1;
    if (direction > 0)
    {
        for (size_t i = 0; i < count; ++i)
            if (indices[i] > current)
                return indices[i];
        return indices[0];
    }
    for (size_t i = count; i > 0; --i)
        if (indices[i - 1] < current)
            return indices[i - 1];
    return indices[count - 1];
}

bool StationManager::copyAll(Station *out) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_stations || !out) return false;
    std::memcpy(out, m_stations, MAX_STATIONS * sizeof(Station));
    return true;
}

bool StationManager::getIdentified(int index, Station &out, uint32_t &identity) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_stations || index < 0 || index >= MAX_STATIONS || !m_stations[index].url[0]) return false;
    out = m_stations[index];
    identity = m_identities[index];
    return true;
}

int StationManager::indexForIdentity(uint32_t identity) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_stations && identity)
        for (int i = 0; i < MAX_STATIONS; ++i)
            if (m_identities[i] == identity && m_stations[i].url[0]) return i;
    return -1;
}

int StationManager::indexForStream(uint32_t identity, const char *url) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_stations && identity && url && *url)
        for (int i = 0; i < MAX_STATIONS; ++i)
            if (m_identities[i] == identity && !std::strcmp(m_stations[i].url, url)) return i;
    return -1;
}
