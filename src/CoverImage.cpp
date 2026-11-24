// Teilimport der Bildprüfung aus RetroRadioCrowPanel10, GPL-3.0. Herkunft in docs/LIZENZEN.md.
#include "CoverImage.h"
#include "SdDirectory.h"
#include <cstring>

bool CoverImage::folderPath(const char *track, char (&out)[256])
{
    out[0] = '\0';
    if (!SdDirectory::validPath(track) || !SdDirectory::supportedName(track)) return false;
    const char *slash = strrchr(track, '/');
    constexpr char name[] = "folder.jpg";
    const size_t prefix = static_cast<size_t>(slash - track) + 1;
    if (prefix + sizeof(name) > sizeof(out)) return false;
    memcpy(out, track, prefix);
    memcpy(out + prefix, name, sizeof(name));
    return true;
}

bool CoverImage::validRange(uint64_t fileBytes, uint32_t offset, uint32_t length)
{
    return length >= 100 && length <= MAX_BYTES && offset <= fileBytes && length <= fileBytes - offset;
}

bool CoverImage::inFolder(const char *track, const char *folder)
{
    if (!SdDirectory::validPath(track) || !SdDirectory::validPath(folder)) return false;
    char parent[256];
    SdDirectory::parent(track, parent);
    return !std::strcmp(parent, folder);
}

CoverImage::Header CoverImage::inspect(const uint8_t *data, size_t length, bool allowPng)
{
    Header result;
    if (!data || length < 8 || length > MAX_BYTES) return result;
    constexpr uint8_t signature[] = {137, 80, 78, 71, 13, 10, 26, 10};
    size_t start = 0;
    bool png = false, jpg = false;
    for (; start + 8 <= length; ++start)
    {
        png = allowPng && !memcmp(data + start, signature, sizeof(signature));
        jpg = data[start] == 255 && data[start + 1] == 216 && data[start + 2] == 255;
        if (png || jpg) break;
    }
    if (!png && !jpg) return result;
    const auto *image = data + start;
    const size_t size = length - start;
    uint32_t width = 0, height = 0;
    if (png)
    {
        const auto be = [](const uint8_t *p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; };
        if (size < 33 || be(image + 8) != 13 || memcmp(image + 12, "IHDR", 4)) return result;
        width = be(image + 16);
        height = be(image + 20);
        if (width > 500 || height > 500) return result;
    }
    else
    {
        size_t pos = 2;
        while (pos + 4 <= size)
        {
            if (image[pos++] != 255) break;
            while (pos < size && image[pos] == 255) ++pos;
            if (pos >= size) break;
            const uint8_t marker = image[pos++];
            if (marker == 217 || marker == 218) break;
            if (marker == 1 || (marker >= 208 && marker <= 215)) continue;
            if (pos + 2 > size) break;
            const uint16_t block = uint16_t(image[pos]) << 8 | image[pos + 1];
            if (block < 2 || block > size - pos) break;
            if (marker >= 192 && marker <= 195 && block >= 8)
            {
                height = uint16_t(image[pos + 3]) << 8 | image[pos + 4];
                width = uint16_t(image[pos + 5]) << 8 | image[pos + 6];
                break;
            }
            pos += block;
        }
        if (width > 8192 || height > 8192) return result;
    }
    if (width && height) result = {png ? Format::Png : Format::Jpeg, start, width, height};
    return result;
}
