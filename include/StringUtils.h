#ifndef PICARDIO_STRING_UTILS_H
#define PICARDIO_STRING_UTILS_H

// Teilimport aus RetroRadioCrowPanel10, GPL-3.0. Quellcommit und Dateien in docs/LIZENZEN.md.
#include <stddef.h>
#include <string.h>

namespace stringutils
{
    /** @brief Kopiert höchstens dstSize-1 Bytes und terminiert das Ziel. nullptr als Quelle erzeugt einen Leerstring. */
    inline void safeCopy(char *dst, size_t dstSize, const char *src)
    {
        if (!dst || dstSize == 0)
            return;
        if (!src)
        {
            dst[0] = '\0';
            return;
        }
        strncpy(dst, src, dstSize - 1);
        dst[dstSize - 1] = '\0';
    }

    /** @brief Kopiert wie safeCopy, kürzt aber an einer UTF-8-Zeichengrenze. */
    inline void safeCopyUtf8(char *dst, size_t dstSize, const char *src)
    {
        safeCopy(dst, dstSize, src);
        if (!dst || dstSize == 0 || !src || strnlen(dst, dstSize) < dstSize - 1)
            return;
        // Die Quelle hat mindestens dstSize-1 Bytes. Ein angeschnittenes Mehrbytezeichen entfällt ganz.
        const size_t end = dstSize - 1;
        size_t start = end;
        while (start > 0 && end - start < 3 && (static_cast<unsigned char>(src[start]) & 0xC0) == 0x80)
            --start;
        if (start < end && static_cast<unsigned char>(src[start]) >= 0xC0)
            dst[start] = '\0';
    }

    /** @brief Feldvariante mit N Bytes einschließlich Nullterminator. */
    template <size_t N>
    inline void safeCopyUtf8(char (&dst)[N], const char *src)
    {
        safeCopyUtf8(dst, N, src);
    }
}

#endif
