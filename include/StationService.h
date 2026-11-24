#ifndef PICARDIO_STATION_SERVICE_H
#define PICARDIO_STATION_SERVICE_H

#include "StationEdit.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Bestätigter Senderstand und getrennt zugeordnetes Ergebnis der letzten Textänderung. */
struct StationSnapshot
{
    enum class State : uint8_t { Loading, Ready, Unavailable };
    enum class Save : uint8_t { Idle, Saving, Saved, Error };
    State state = State::Loading;
    Save save = Save::Idle;
    uint32_t revision = 0;
    uint32_t sequence = 0;
    uint32_t editId = 0;
    Save editSave = Save::Idle;
    bool lastWasEdit = false;
    uint32_t listId = 0;
    Save listSave = Save::Idle;
    uint16_t count = 0;
    uint16_t favorites = 0;
    bool persisted = false;
};

/** @brief Einziger Besitzer des Sender-Flashzugriffs. Bedienpfade kopieren nur RAM-Daten. */
class StationService
{
public:
    enum class EditResult : uint8_t { Accepted, Invalid, Changed, Busy };
    /** @brief Lädt die Senderliste asynchron in einmalig angelegte PSRAM-Puffer. */
    bool begin();
    /** @brief Reiht eine Änderung ein. Während des Speicherns werden weitere Änderungen abgewiesen. */
    bool setFavorite(int index, bool favorite);
    /** @brief Reiht geprüfte Textfelder nur zum erwarteten Stand ein und liefert eine eigene Speicherkennung. */
    EditResult edit(int index, uint32_t revision, const StationEdit &value, uint32_t &id);
    /** @brief Übernimmt eine vollständige Liste oder Permutation exklusiv zum bestätigten Stand. */
    EditResult replace(uint32_t revision, const Station *values, const uint8_t *order, uint32_t &id);
    /** @brief Kopiert alle Slots und ihre Revision konsistent, niemals während eines Speicherauftrags. */
    bool copyAll(Station *out, uint32_t &revision) const;
    /** @brief Liefert Sender und stabile Kennung aus demselben RAM-Stand. */
    bool getIdentified(int index, Station &out, uint32_t &identity) const { return m_ready.load() && m_manager.getIdentified(index, out, identity); }
    /** @brief Löst stabile Senderkennungen auch nach mehreren Listenänderungen auf. */
    int indexForIdentity(uint32_t identity) const { return m_ready.load() ? m_manager.indexForIdentity(identity) : -1; }
    /** @brief Prüft Kennung und gestartete URL gemeinsam gegen den bestätigten Stand. */
    int indexForStream(uint32_t identity, const char *url) const { return m_ready.load() ? m_manager.indexForStream(identity, url) : -1; }
    /** @brief Liefert Zustand und Speicherergebnis ohne Flashzugriff. */
    StationSnapshot snapshot() const;
    /** @brief Kopiert einen belegten Sender aus dem bestätigten RAM-Stand. */
    bool getStation(int index, Station &out) const;
    /** @brief Liefert die belegten Sender, optional auf Favoriten begrenzt. */
    size_t list(bool favoritesOnly, int (&indices)[MAX_STATIONS]) const;
    /** @brief Findet den Nachbarn mit Umlauf, bei leerer Auswahl -1. */
    int adjacent(int current, int direction, bool favoritesOnly) const;

private:
    struct Request { int index = -1; bool favorite = false; uint32_t editId = 0; StationEdit edit; uint32_t listId = 0; bool reorder = false; uint8_t order[MAX_STATIONS] = {}; };
    static void task(void *context);
    void run();
    StationManager m_manager;
    QueueHandle_t m_requests = nullptr;
    QueueHandle_t m_status = nullptr;
    std::atomic<bool> m_ready{false};
    std::atomic<bool> m_busy{false};
    uint32_t m_nextEditId = 0;
    uint32_t m_nextListId = 0;
    Station *m_pending = nullptr;
};

#endif
