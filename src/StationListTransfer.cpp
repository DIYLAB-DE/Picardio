#include "StationListTransfer.h"
#include "WebProtocol.h"
#include <cstring>

namespace
{
    struct Lines
    {
        char *next;
        char *take()
        {
            char *value = next;
            if (next) { char *end = std::strchr(next, '\n'); next = end ? end + 1 : nullptr; if (end) *end = 0; }
            return value;
        }
    };
    bool prepare(char *body, size_t length)
    {
        if (!body || !length || length > StationListTransfer::MAX_BODY || std::memchr(body, 0, length)) return false;
        body[length] = 0;
        return true;
    }
    bool text(Lines &lines, char *out, size_t capacity)
    {
        const char *value = lines.take();
        if (!value || std::strlen(value) >= capacity) return false;
        std::strcpy(out, value);
        return true;
    }
}

bool StationListTransfer::order(char *body, size_t length, uint32_t &revision, uint8_t (&indices)[MAX_STATIONS])
{
    if (!prepare(body, length)) return false;
    Lines lines{body};
    if (!WebProtocol::number(lines.take(), revision)) return false;
    bool seen[MAX_STATIONS]{};
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        uint32_t index;
        if (!WebProtocol::number(lines.take(), index) || index >= MAX_STATIONS || seen[index]) return false;
        seen[index] = true;
        indices[i] = index;
    }
    return !lines.next;
}

bool StationListTransfer::parse(char *body, size_t length, uint32_t &revision, Station *out)
{
    if (!out || !prepare(body, length)) return false;
    Lines lines{body};
    if (!WebProtocol::number(lines.take(), revision)) return false;
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        StationEdit value;
        uint32_t favorite;
        if (!text(lines, value.shortName, sizeof(value.shortName)) || !text(lines, value.name, sizeof(value.name)) ||
            !text(lines, value.url, sizeof(value.url)) || !WebProtocol::number(lines.take(), favorite) || favorite > 1) return false;
        if (value.url[0] ? !value.valid() : value.shortName[0] || value.name[0] || favorite) return false;
        out[i] = Station{};
        std::memcpy(out[i].shortName, value.shortName, sizeof(value.shortName));
        std::memcpy(out[i].name, value.name, sizeof(value.name));
        std::memcpy(out[i].url, value.url, sizeof(value.url));
        out[i].preset = favorite != 0;
    }
    return !lines.next;
}
