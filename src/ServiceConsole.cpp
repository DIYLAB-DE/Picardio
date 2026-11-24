#include "ServiceConsole.h"

#include <Arduino.h>
#include <cstring>
#include <cstdlib>

namespace
{
    int nibble(char c)
    {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    }

    bool stationNumber(const char *text, int &index, char *&end)
    {
        if (text[0] < '0' || text[0] > '9')
            return false;
        const long number = std::strtol(text, &end, 10);
        if (number < 1 || number > MAX_STATIONS)
            return false;
        index = static_cast<int>(number - 1);
        return true;
    }
}

bool ServiceConsole::decode(const char *hex, char *output, size_t capacity)
{
    const size_t length = strlen(hex);
    if (length % 2 || length / 2 >= capacity)
        return false;
    for (size_t index = 0; index < length / 2; ++index)
    {
        const int hi = nibble(hex[index * 2]);
        const int lo = nibble(hex[index * 2 + 1]);
        if (hi < 0 || lo < 0 || (hi == 0 && lo == 0))
            return false;
        output[index] = static_cast<char>(hi * 16 + lo);
    }
    output[length / 2] = '\0';
    return true;
}

void ServiceConsole::execute()
{
    if (!strcmp(m_line, "SCREENSHOT"))
    {
        m_captureRequested = true;
        return;
    }
    if (!strcmp(m_line, "HELLO"))
    {
        Serial.println("PICARDIO READY");
        return;
    }
    if (!strcmp(m_line, "SDCHECK"))
    {
        Serial.println(m_sd.check() ? "SD CHECK QUEUED" : "SD CHECK ERROR");
        return;
    }
    if (!strncmp(m_line, "SD ", 3))
    {
        bool ok = false;
        const char *command = m_line + 3;
        if (!strncmp(command, "LIST ", 5)) ok = m_player.navigate(command + 5);
        else if (!strcmp(command, "UP")) ok = m_player.parent();
        else if (!strcmp(command, "PLAY")) ok = m_player.request(SdController::Action::PlayPause);
        else if (!strcmp(command, "STOP")) ok = m_player.request(SdController::Action::Stop);
        else if (!strcmp(command, "NEXT")) ok = m_player.request(SdController::Action::Next);
        else if (!strcmp(command, "PREV")) ok = m_player.request(SdController::Action::Previous);
        else if (!strncmp(command, "SELECT ", 7) || !strncmp(command, "FOLDER ", 7) || !strncmp(command, "ENTRY ", 6))
        {
            const bool select = command[0] == 'S';
            const bool folder = command[0] == 'F';
            const char *number = command + (select || folder ? 7 : 6);
            char *end;
            const unsigned long index = std::strtoul(number, &end, 10);
            if (number[0] >= '0' && number[0] <= '9' && !*end && index && index <= SdDirectory::MAX_ENTRIES)
            {
                const auto browser = m_sd.browser();
                if (select) ok = m_player.select(browser.requestId, index - 1);
                else if (folder) ok = m_player.playFolder(browser.requestId, index - 1);
                else
                {
                    SdFileEntry entry;
                    ok = m_sd.entry(browser.requestId, index - 1, entry);
                    if (ok) Serial.printf("SD ENTRY index=%lu dir=%u path=%s\n", index, entry.directory, entry.path);
                }
            }
        }
        Serial.println(ok ? "SD COMMAND QUEUED" : "SD COMMAND ERROR");
        return;
    }
    if (!strncmp(m_line, "RADIO ", 6))
    {
        RadioController::Action command;
        if (!strcmp(m_line + 6, "PLAY"))
            command = RadioController::Action::Play;
        else if (!strcmp(m_line + 6, "STOP"))
            command = RadioController::Action::Stop;
        else if (!strcmp(m_line + 6, "DOWN"))
            command = RadioController::Action::Quieter;
        else if (!strcmp(m_line + 6, "UP"))
            command = RadioController::Action::Louder;
        else if (!strcmp(m_line + 6, "PREV"))
            command = RadioController::Action::Previous;
        else if (!strcmp(m_line + 6, "NEXT"))
            command = RadioController::Action::Next;
        else
        {
            Serial.println("RADIO COMMAND ERROR");
            return;
        }
        Serial.println(m_radio.request(command) ? "RADIO COMMAND QUEUED" : "RADIO COMMAND ERROR");
        return;
    }
    if (!strncmp(m_line, "FILTER ", 7))
    {
        const bool favorites = !strcmp(m_line + 7, "FAV");
        if (!favorites && strcmp(m_line + 7, "ALL"))
            Serial.println("STATIONS COMMAND ERROR");
        else
        {
            m_radio.setFavoritesOnly(favorites);
            Serial.printf("STATIONS filter=%s selected=%d\n", favorites ? "FAV" : "ALL", m_radio.selected() + 1);
        }
        return;
    }
    if (!strncmp(m_line, "STATION ", 8) || !strncmp(m_line, "STATION? ", 9) || !strncmp(m_line, "FAVORITE ", 9))
    {
        const bool query = m_line[7] == '?';
        const bool favorite = m_line[0] == 'F';
        int index = -1;
        char *end = nullptr;
        bool ok = stationNumber(m_line + (query || favorite ? 9 : 8), index, end);
        if (favorite)
            ok = ok && end[0] == ' ' && (end[1] == '0' || end[1] == '1') && end[2] == '\0' && m_radio.setFavorite(index, end[1] == '1');
        else if (query)
        {
            Station station;
            if (ok && !*end && m_stations.getStation(index, station))
            {
                Serial.printf("STATIONS number=%d favorite=%u name=%s\n", index + 1, station.preset, station.shortName);
                return;
            }
            ok = false;
        }
        else
            ok = ok && !*end && m_radio.select(index);
        Serial.println(ok ? "STATIONS COMMAND QUEUED" : "STATIONS COMMAND ERROR");
        return;
    }
    constexpr char prefix[] = "WIFIHEX ";
    if (strncmp(m_line, prefix, sizeof(prefix) - 1))
    {
        Serial.println("CONFIG ERROR");
        return;
    }
    char *ssid = m_line + sizeof(prefix) - 1;
    char *separator = strchr(ssid, ' ');
    WifiCredentials credentials;
    bool ok = separator != nullptr;
    if (separator)
    {
        *separator = '\0';
        ok = decode(ssid, credentials.ssid, sizeof(credentials.ssid)) &&
             decode(separator + 1, credentials.password, sizeof(credentials.password)) &&
             m_wifi.configure(credentials);
    }
    memset(&credentials, 0, sizeof(credentials));
    Serial.println(ok ? "CONFIG QUEUED" : "CONFIG ERROR");
}

void ServiceConsole::poll(uint32_t now)
{
    if ((m_length || m_overflow) && now - m_lastByte > 2000)
    {
        memset(m_line, 0, sizeof(m_line));
        m_length = 0;
        m_overflow = false;
        Serial.println("CONFIG TIMEOUT");
    }
    for (unsigned count = 0; count < 64 && Serial.available(); ++count)
    {
        const char c = static_cast<char>(Serial.read());
        m_lastByte = now;
        if (c == '\r')
            continue;
        if (c == '\n')
        {
            if (!m_overflow && m_length)
                execute();
            else if (m_overflow)
                Serial.println("CONFIG ERROR");
            memset(m_line, 0, sizeof(m_line));
            m_length = 0;
            m_overflow = false;
        }
        else if (!m_overflow)
        {
            if (c == '\0' || m_length + 1 >= sizeof(m_line))
                m_overflow = true;
            else
                m_line[m_length++] = c;
        }
    }
}

bool ServiceConsole::takeCaptureRequest()
{
    const bool requested = m_captureRequested;
    m_captureRequested = false;
    return requested;
}
