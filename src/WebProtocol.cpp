#include "WebProtocol.h"
#include "SdDirectory.h"
#include <cstdio>
#include <cstring>

bool WebProtocol::routeAllowed(bool setup, bool post, const char *path)
{
    const auto is = [&](const char *expected) { return std::strcmp(path, expected) == 0; };
    if (post) return setup ? is("/api/wifi") || is("/api/wifi/scan") || is("/api/command") :
                            !is("/api/wifi") && !is("/api/wifi/scan");
    if (setup) return is("/") || is("/setup.html") || is("/api/state") || is("/api/wifi/scan") ||
                      is("/setup.js") || is("/wifi.js") || is("/texts.js") || is("/app.css") || is("/theme.css") ||
                      is("/oswald.ttf") || is("/noto.ttf") || is("/OFL-Oswald.txt") || is("/OFL-NotoSans.txt") || is("/OFL-Dosis.txt");
    return !is("/setup.html") && !is("/setup.js") && !is("/wifi.js") && !is("/api/wifi/scan");
}

bool WebProtocol::stationEdit(char *body, size_t length, uint32_t &index, uint32_t &revision, StationEdit &out)
{
    if (!body || !length || length > STATION_EDIT_BODY_MAX || std::memchr(body, 0, length)) return false;
    body[length] = 0;
    char *fields[5] = {body};
    unsigned count = 1;
    for (size_t i = 0; i < length; ++i)
        if (body[i] == '\n')
        {
            if (count == 5) return false;
            body[i] = 0;
            fields[count++] = body + i + 1;
        }
    if (count != 5 || !number(fields[0], index) || index >= MAX_STATIONS || !number(fields[1], revision)) return false;
    if (std::strlen(fields[2]) >= sizeof(out.shortName) || std::strlen(fields[3]) >= sizeof(out.name) || std::strlen(fields[4]) >= sizeof(out.url)) return false;
    out = StationEdit{};
    std::strcpy(out.shortName, fields[2]);
    std::strcpy(out.name, fields[3]);
    std::strcpy(out.url, fields[4]);
    return out.valid();
}

bool WebProtocol::number(const char *text, uint32_t &out)
{
    if (!text || !*text) return false;
    uint32_t value = 0;
    for (; *text; ++text)
    {
        if (*text < '0' || *text > '9' || value > (UINT32_MAX - uint32_t(*text - '0')) / 10) return false;
        value = value * 10 + (*text - '0');
    }
    out = value;
    return true;
}

bool WebProtocol::parse(const char *text, Command &out)
{
    if (!text || strnlen(text, 96) >= 96) return false;
    char copy[96];
    std::strcpy(copy, text);
    char *args[3] = {copy, nullptr, nullptr};
    unsigned count = 1;
    for (char *p = copy; *p; ++p)
        if (*p == ' ')
        {
            if (count == 3 || p == copy || p[-1] == 0 || !p[1]) return false;
            *p = 0;
            args[count++] = p + 1;
        }
    struct Spec { const char *name; Action action; unsigned args; };
    constexpr Spec specs[] = {
        {"radio.play", Action::RadioPlay, 0}, {"radio.stop", Action::RadioStop, 0},
        {"radio.previous", Action::RadioPrevious, 0}, {"radio.next", Action::RadioNext, 0},
        {"quieter", Action::Quieter, 0}, {"louder", Action::Louder, 0},
        {"station", Action::Station, 1}, {"favorite", Action::Favorite, 2}, {"filter", Action::Filter, 1},
        {"sd.open", Action::SdOpen, 0}, {"sd.parent", Action::SdParent, 0},
        {"sd.select", Action::SdSelect, 2}, {"sd.folder", Action::SdFolder, 2},
        {"sd.play", Action::SdPlay, 0}, {"sd.stop", Action::SdStop, 0},
        {"sd.previous", Action::SdPrevious, 0}, {"sd.next", Action::SdNext, 0}, {"language", Action::Language, 1},
        {"brightness", Action::Brightness, 1}, {"sd.repeat", Action::SdRepeat, 1}, {"sd.shuffle", Action::SdShuffle, 1}
    };
    for (const auto &spec : specs)
    {
        if (std::strcmp(args[0], spec.name)) continue;
        Command value;
        value.action = spec.action;
        if (count != spec.args + 1 || (spec.args && !number(args[1], value.first)) || (spec.args == 2 && !number(args[2], value.second))) return false;
        if ((spec.action == Action::Station || spec.action == Action::Favorite) && value.first >= 70) return false;
        if ((spec.action == Action::Filter || spec.action == Action::Language) && value.first > 1) return false;
        if (spec.action == Action::Favorite && value.second > 1) return false;
        if (spec.action == Action::Brightness && (value.first < 5 || value.first > 100)) return false;
        if (spec.action == Action::SdRepeat && value.first > 2) return false;
        if (spec.action == Action::SdShuffle && value.first > 1) return false;
        if ((spec.action == Action::SdSelect || spec.action == Action::SdFolder) && (!value.first || value.second >= SdDirectory::MAX_ENTRIES)) return false;
        out = value;
        return true;
    }
    return false;
}

bool WebProtocol::path(const char *encoded, char (&out)[256])
{
    if (!encoded) return false;
    const auto hex = [](char c) -> int { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : c >= 'a' && c <= 'f' ? c - 'a' + 10 : -1; };
    size_t used = 0;
    for (size_t i = 0; encoded[i]; ++i)
    {
        unsigned char c = encoded[i];
        if (c == '%')
        {
            if (!encoded[i + 1] || !encoded[i + 2]) return false;
            const int a = hex(encoded[i + 1]), b = hex(encoded[i + 2]);
            if (a < 0 || b < 0) return false;
            c = (a << 4) | b;
            i += 2;
        }
        if (!c || used + 1 >= sizeof(out)) return false;
        out[used++] = c;
    }
    out[used] = 0;
    return SdDirectory::validPath(out);
}

void WebJson::append(const char *value, size_t length)
{
    if (!m_ok || m_used >= m_capacity || length >= m_capacity - m_used) { m_ok = false; return; }
    std::memcpy(m_buffer + m_used, value, length);
    m_used += length;
    m_buffer[m_used] = 0;
}
void WebJson::raw(const char *value) { append(value, std::strlen(value)); }
void WebJson::number(int64_t value) { char number[24]; std::snprintf(number, sizeof(number), "%lld", static_cast<long long>(value)); raw(number); }
void WebJson::string(const char *value)
{
    raw("\"");
    for (const unsigned char *p = reinterpret_cast<const unsigned char *>(value); *p; ++p)
    {
        if (*p == '"' || *p == '\\') { raw("\\"); append(reinterpret_cast<const char *>(p), 1); }
        else if (*p < 32) { char escaped[7]; std::snprintf(escaped, sizeof(escaped), "\\u%04x", *p); raw(escaped); }
        else append(reinterpret_cast<const char *>(p), 1);
    }
    raw("\"");
}
