#include "StationEdit.h"
#include "SdDirectory.h"
#include <cstring>

namespace
{
    bool nameValid(const char *value, size_t capacity)
    {
        if (!SdDirectory::validText(value, capacity) || !value[0]) return false;
        const size_t length = std::strlen(value);
        if (value[0] == ' ' || value[length - 1] == ' ') return false;
        // Zeilentrenner und unsichtbare C1-Steuerzeichen sind auch in gültigem UTF-8 kein Sendername.
        for (size_t i = 0; i < length; ++i)
            if ((static_cast<uint8_t>(value[i]) == 0xc2 && static_cast<uint8_t>(value[i + 1]) >= 0x80 && static_cast<uint8_t>(value[i + 1]) <= 0x9f) ||
                (static_cast<uint8_t>(value[i]) == 0xe2 && static_cast<uint8_t>(value[i + 1]) == 0x80 &&
                 (static_cast<uint8_t>(value[i + 2]) == 0xa8 || static_cast<uint8_t>(value[i + 2]) == 0xa9))) return false;
        return true;
    }

    int hex(char value)
    {
        if (value >= '0' && value <= '9') return value - '0';
        if (value >= 'a' && value <= 'f') return value - 'a' + 10;
        if (value >= 'A' && value <= 'F') return value - 'A' + 10;
        return -1;
    }

    bool urlValid(const char *url)
    {
        const size_t length = strnlen(url, STATION_URL_SIZE);
        if (length == STATION_URL_SIZE) return false;
        const char *host = !std::strncmp(url, "http://", 7) ? url + 7 : !std::strncmp(url, "https://", 8) ? url + 8 : nullptr;
        if (!host || !*host) return false;
        const char *end = host + std::strcspn(host, ":/?");
        // DNS-Namen und IPv4 in ASCII. IPv6, Zugangsdaten und Fragmente sind bewusst nicht Teil des Eingabeformats.
        unsigned label = 0;
        for (const char *p = host; p < end; ++p)
        {
            const char c = *p;
            if (c == '.') { if (!label || p[-1] == '-') return false; label = 0; continue; }
            if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) return false;
            if ((!label && c == '-') || ++label > 63) return false;
        }
        if (!label || end[-1] == '-') return false;
        if (*end == ':')
        {
            const char *start = ++end;
            unsigned port = 0;
            while (*end >= '0' && *end <= '9') { port = port * 10 + (*end++ - '0'); if (port > 65535) return false; }
            if (end == start || !port || (*end && *end != '/' && *end != '?')) return false;
        }
        for (const char *p = end; *p; ++p)
        {
            const unsigned char c = *p;
            if (c == '%')
            {
                if (!p[1] || !p[2] || hex(p[1]) < 0 || hex(p[2]) < 0) return false;
                const int decoded = hex(p[1]) * 16 + hex(p[2]);
                if (decoded < 32 || decoded == 127) return false;
                p += 2;
            }
            else if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || std::strchr("-._~!$&'()*+,;=:@/?", c))) return false;
        }
        return true;
    }
}

bool StationEdit::valid() const
{
    return nameValid(shortName, sizeof(shortName)) && nameValid(name, sizeof(name)) && urlValid(url);
}
