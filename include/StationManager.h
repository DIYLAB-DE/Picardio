#ifndef PICARDIO_STATION_MANAGER_H
#define PICARDIO_STATION_MANAGER_H

// Teilimport aus RetroRadioCrowPanel10, GPL-3.0. Herkunft und Anpassungen in docs/LIZENZEN.md.
#include <cstddef>
#include <cstdint>
#include <mutex>

constexpr size_t STATION_SHORTNAME_SIZE = 24;
constexpr size_t STATION_NAME_SIZE = 64;
constexpr size_t STATION_URL_SIZE = 256;
constexpr int MAX_STATIONS = 70;
constexpr uint32_t STATIONS_MAGIC = 0x534E5453;
constexpr uint16_t STATIONS_FORMAT_VERSION = 2;
constexpr uint32_t STATIONS_SLOT_SIZE = 0x8000;
constexpr uint32_t STATIONS_SLOT_COUNT = 2;

struct StationEdit;

/** @brief Senderdaten im RAM für Anzeige und Wiedergabe. Leere Slots haben keine URL. */
struct Station
{
    char shortName[STATION_SHORTNAME_SIZE] = {};
    char name[STATION_NAME_SIZE] = {};
    char url[STATION_URL_SIZE] = {};
    bool preset = false;
};

/** @brief Persistenter Datensatz, binär kompatibel zum CrowPanel-Format 2. */
struct StationRecord
{
    char shortName[STATION_SHORTNAME_SIZE];
    char name[STATION_NAME_SIZE];
    char url[STATION_URL_SIZE];
    uint8_t preset;
    uint8_t padding[3];
};

/** @brief Wird nach den Datensätzen geschrieben, Kopf- und Daten-CRC müssen stimmen. */
struct StationsSlotHeader
{
    uint32_t magic;
    uint16_t version;
    uint16_t count;
    uint32_t sequence;
    uint32_t length;
    uint32_t dataCrc;
    uint32_t headerCrc;
};

static_assert(sizeof(StationRecord) == 348 && sizeof(StationsSlotHeader) == 24, "Flashformat der Senderliste");
static_assert(sizeof(StationsSlotHeader) + MAX_STATIONS * sizeof(StationRecord) <= STATIONS_SLOT_SIZE, "Senderliste passt in einen Platz");

/** @brief Zwei geprüfte Flashstände. Laden und Speichern gehören allein dem Senderworker, RAM-Kopien sind synchronisiert. */
class StationManager
{
public:
    /** @brief Gibt die einmalig angelegten PSRAM-Puffer frei. Nur ohne laufende Zugriffe verwenden. */
    ~StationManager();
    /** @brief Lädt Format 2 oder die Defaults ins RAM. Schreibt nichts in den Flash. */
    bool loadStations();
    /** @brief Speichert eine Favoritenänderung, RAM ändert sich erst nach erfolgreichem Prüflesen. */
    bool saveFavorite(int index, bool favorite);
    /** @brief Speichert alle Textfelder atomar und erhält den aktuellen Favoriten. */
    bool saveEdit(int index, const StationEdit &edit);
    /** @brief Speichert genau 70 geprüfte Plätze. order ordnet neuen Plätzen alte Indizes zu. */
    bool saveList(const Station *stations, const uint8_t *order = nullptr);
    /** @brief Kopiert alle Plätze einschließlich leerer Slots unter einer gemeinsamen Sperre. */
    bool copyAll(Station *out) const;
    /** @brief Kopiert Sender und stabile Kennung atomar. */
    bool getIdentified(int index, Station &out, uint32_t &identity) const;
    /** @brief Löst eine stabile Kennung auf, fehlende Sender ergeben -1. */
    int indexForIdentity(uint32_t identity) const;
    /** @brief Löst laufende Quellen nur bei weiterhin passender URL auf. */
    int indexForStream(uint32_t identity, const char *url) const;
    /** @brief Kopiert einen belegten Sender, ohne Flashzugriff. */
    bool getStation(int index, Station &out) const;
    /** @brief Liefert belegte Indizes in Senderreihenfolge, optional nur Favoriten. */
    size_t list(bool favoritesOnly, int (&indices)[MAX_STATIONS]) const;
    /** @brief Liefert den nächsten belegten Index mit Umlauf, oder -1 bei leerer Auswahl. */
    int adjacent(int current, int direction, bool favoritesOnly) const;
    /** @brief Folgezähler des zuletzt bestätigten Flashstands. Nur im Senderworker lesen. */
    uint32_t sequence() const { return m_sequence; }
    /** @brief Mindestens ein gültiger Flashstand geladen oder geschrieben. Nur im Senderworker lesen. */
    bool persisted() const { return m_persisted; }

private:
    bool saveStation(int index, const Station &station);
    bool saveRecords(const Station *stations, int index, const Station *single, const uint8_t *order);
    void loadDefaults();
    void install(const StationRecord *records, size_t count);
    Station *m_stations = nullptr;
    uint32_t m_identities[MAX_STATIONS] = {};
    uint32_t m_nextIdentity = MAX_STATIONS;
    StationRecord *m_records = nullptr;
    mutable std::mutex m_mutex;
    uint32_t m_sequence = 0;
    bool m_persisted = false;
};

#endif
