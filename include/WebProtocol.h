#ifndef PICARDIO_WEB_PROTOCOL_H
#define PICARDIO_WEB_PROTOCOL_H

#include <cstddef>
#include <cstdint>
#include "StationEdit.h"

/** @brief Begrenztes HTTP-Befehlsformat ohne Allokationen. */
namespace WebProtocol
{
    constexpr size_t STATION_EDIT_BODY_MAX = 2 + 10 + (STATION_SHORTNAME_SIZE - 1) + (STATION_NAME_SIZE - 1) + (STATION_URL_SIZE - 1) + 4;
    enum class Action : uint8_t { RadioPlay, RadioStop, RadioPrevious, RadioNext, Quieter, Louder, Station, Favorite, Filter, SdOpen, SdParent, SdSelect, SdFolder, SdPlay, SdStop, SdPrevious, SdNext, Language, Brightness, SdRepeat, SdShuffle };
    struct Command { Action action = Action::RadioStop; uint32_t first = 0, second = 0; };
    /** @brief Prüft einen vollständigen Befehl, inklusive Argumentzahl und Zahlenüberlauf. */
    bool parse(const char *text, Command &out);
    /** @brief Liest ausschließlich eine vorzeichenlose Dezimalzahl. */
    bool number(const char *text, uint32_t &out);
    /** @brief Liest fünf LF-getrennte Felder ohne End-LF oder Nullbytes. Puffer benötigt length plus ein Abschlussbyte. */
    bool stationEdit(char *body, size_t length, uint32_t &index, uint32_t &revision, StationEdit &out);
    /** @brief Dekodiert genau einen URL-kodierten UTF-8-Pfad, ohne Nullbytes oder Abschneiden. */
    bool path(const char *encoded, char (&out)[256]);
    /** @brief Trennt erlaubte Einrichtungspfade von Portalpfaden, unabhängig vom Host-Header. */
    bool routeAllowed(bool setup, bool post, const char *path);
}

/** @brief JSON-Ausgabe in einem wiederverwendbaren Puffer. Überlauf macht das gesamte Ergebnis ungültig. */
class WebJson
{
public:
    /** @brief Verwendet ausschließlich den bereitgestellten Speicher. */
    WebJson(char *buffer, size_t capacity) : m_buffer(buffer), m_capacity(capacity) { if (capacity) buffer[0] = 0; }
    /** @brief Hängt konstante JSON-Struktur an. */
    void raw(const char *value);
    /** @brief Hängt eine korrekt maskierte JSON-Zeichenkette an. */
    void string(const char *value);
    /** @brief Hängt eine Dezimalzahl an. */
    void number(int64_t value);
    /** @brief Länge der vollständigen Ausgabe, null bei Überlauf. */
    size_t size() const { return m_ok ? m_used : 0; }
private:
    void append(const char *value, size_t length);
    char *m_buffer;
    size_t m_capacity, m_used = 0;
    bool m_ok = true;
};

#endif
