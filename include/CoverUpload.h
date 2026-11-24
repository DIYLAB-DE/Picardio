#ifndef PICARDIO_COVER_UPLOAD_H
#define PICARDIO_COVER_UPLOAD_H

#include "SdDirectory.h"
#include <sys/types.h>

/** @brief Prüft und ersetzt ausschließlich folder.jpg, ohne unvollständige Daten sichtbar zu machen. */
namespace CoverUpload
{
    constexpr size_t DECODER_BYTES = 4096;
    enum class Result : uint8_t { Saved, Cancelled, Invalid, Exists, Card, Error, Recovery };
    struct Outcome { Result result = Result::Error; bool changed = false; };
    /** @brief Einzelne I/O-Operationen bleiben mit dem Decoder serialisiert. */
    class Access : public SdDirectory::Access
    {
    public:
        /** @brief Gibt Rechenzeit zwischen JPEG-Blöcken frei. */
        virtual void yield() = 0;
        /** @brief Schreibt einen begrenzten Block, im Hosttest mit Fehlern ersetzbar. */
        virtual ssize_t write(int file, const uint8_t *bytes, size_t count);
        /** @brief Benennt innerhalb desselben Ordners um, im Hosttest mit Fehlern ersetzbar. */
        virtual int rename(const char *from, const char *to);
    };
    /** @brief Prüft Ordner- und Reservenamenlängen, die Kartenwurzel ist kein Albumordner. */
    bool validFolder(const char *folder);
    /** @brief Prüft Signatur, Größen und vollständige Dekodierbarkeit mit dem Firmware-JPEG-Decoder. */
    bool validJpeg(const uint8_t *bytes, size_t count, void *decoderBuffer, Access &access);
    /** @brief Schreibt geprüftes JPEG über eine exklusive temporäre Datei und erhält das alte Cover bis zur Übernahme. Nur SD-Worker. */
    Outcome save(const char *mount, const char *folder, const uint8_t *bytes, size_t count, bool replace, void *decoderBuffer, Access &access);
}

#endif
