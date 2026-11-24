#ifndef PICARDIO_SD_DIRECTORY_H
#define PICARDIO_SD_DIRECTORY_H

#include <cstddef>
#include <cstdint>

/** @brief Kopierter Karteneintrag mit mount-relativem UTF-8-Pfad. Keine offenen Handles. */
struct SdFileEntry
{
    char path[256] = {};
    char name[128] = {};
    uint64_t size = 0;
    bool directory = false;
};

/** @brief Begrenzter Ordnerleser mit Pfadprüfung, Ordnern vor Audiodateien und alphabetischer Sortierung. */
namespace SdDirectory
{
    constexpr size_t MAX_ENTRIES = 128;
    constexpr unsigned MAX_INSPECTED = 2000;
    enum class State : uint8_t { Loading, Ready, Limit, Error, Cancelled };
    struct Result { State state = State::Error; uint16_t count = 0, skipped = 0; };
    /** @brief Serialisiert einzelne Kartenoperationen mit dem Audioworker. */
    class Access
    {
    public:
        virtual ~Access() = default;
        /** @brief Reserviert den Kartenzugriff ausschließlich im Dienstworker. */
        virtual void lock() = 0;
        /** @brief Gibt den Kartenzugriff frei und lässt andere Worker weiterlaufen. */
        virtual void unlock() = 0;
        /** @brief Veralteter Auftrag oder verlorene Karte. */
        virtual bool cancelled() = 0;
    };
    /** @brief Prüft Terminierung, UTF-8 und unzulässige Steuerzeichen. */
    bool validText(const char *value, size_t capacity);
    /** @brief Akzeptiert absolute mount-relative Pfade ohne Punktsegmente oder leere Komponenten. */
    bool validPath(const char *path);
    /** @brief Unterstützte Endungen des vorhandenen Decoders, ohne Zusage einer Gerätetestabdeckung. */
    bool supportedName(const char *name);
    /** @brief Verbindet Ordner und Eintrag ohne Abschneiden eines Dateipfads. */
    bool join(char (&target)[256], const char *parent, const char *name);
    /** @brief Ermittelt den Elternordner, die Kartenwurzel bleibt bei sich. */
    void parent(const char *path, char (&target)[256]);
    /** @brief Listet maximal 128 Ordner/Audiodateien. Nur Worker, Ergebnisse im vorab angelegten Puffer. */
    Result scan(const char *mount, const char *path, SdFileEntry *entries, Access &access);
}

#endif
