#ifndef PICARDIO_COVER_IMAGE_H
#define PICARDIO_COVER_IMAGE_H

#include <cstddef>
#include <cstdint>

/** @brief Begrenzte Bildprüfung vor der Dekodierung, ohne Dateizugriffe oder Allokationen. */
namespace CoverImage
{
    constexpr size_t MAX_BYTES = 1000000;
    constexpr int SIZE = 64;
    constexpr int WEB_SIZE = 256;
    constexpr int DECODE_SIZE = 512;
    enum class Format : uint8_t { None, Jpeg, Png };
    struct Header { Format format = Format::None; size_t offset = 0; uint32_t width = 0, height = 0; };
    /** @brief Ermittelt folder.jpg direkt neben dem Titel, ohne einen Pfad abzuschneiden. */
    bool folderPath(const char *track, char (&out)[256]);
    /** @brief Vergleicht ein Coverziel mit einem Titelordner ohne Dateizugriff. */
    bool inFolder(const char *track, const char *folder);
    /** @brief Prüft einen eingebetteten Bildbereich ohne Additionsüberlauf. */
    bool validRange(uint64_t fileBytes, uint32_t offset, uint32_t length);
    /** @brief Sucht JPEG, optional PNG, und prüft die festen Grenzen für Dateigröße und Bildmaße. */
    Header inspect(const uint8_t *data, size_t length, bool allowPng);
    /** @brief Mittelt eine Zielzeile kanalweise aus ganzen RGB565-Pixelflächen. y und out müssen eine gültige Zielzeile bezeichnen. */
    template<int SourceSize, int TargetSize, typename Pixel>
    void averageRow(int y, uint16_t *out, Pixel pixel)
    {
        static_assert(TargetSize > 0 && SourceSize >= TargetSize && SourceSize % TargetSize == 0, "Ganzzahliger Verkleinerungsfaktor erforderlich");
        constexpr int factor = SourceSize / TargetSize;
        constexpr unsigned count = factor * factor;
        for (int x = 0; x < TargetSize; ++x)
        {
            uint32_t red = 0, green = 0, blue = 0;
            for (int dy = 0; dy < factor; ++dy)
                for (int dx = 0; dx < factor; ++dx)
                {
                    const uint16_t color = pixel(x * factor + dx, y * factor + dy);
                    red += color >> 11;
                    green += (color >> 5) & 63;
                    blue += color & 31;
                }
            out[x] = ((red + count / 2) / count << 11) | ((green + count / 2) / count << 5) | ((blue + count / 2) / count);
        }
    }
}

/** @brief Kopierter Bildauftrag aus dem Audioworker, ohne Dateihandle oder Decoderzeiger. */
struct SdCoverRequest
{
    uint32_t id = 0, playback = 0, media = 0;
    uint32_t offset = 0, length = 0;
    bool invalidEmbedded = false;
    char path[256] = {};
};

/** @brief Kennung des fertigen Pixelsatzes. Die Pixel werden getrennt und nicht blockierend kopiert. */
struct SdCoverFrame
{
    enum class State : uint8_t { Missing, Loading, Ready, Error };
    State state = State::Missing;
    uint32_t id = 0, playback = 0, media = 0;
    bool folder = false;
    uint32_t revision = 0;
};

#endif
