#include "WifiConfiguration.h"
#include "SdDirectory.h"
#include <cstring>
#include <cstdio>
#include <algorithm>

namespace
{
    constexpr uint32_t ATTEMPT_MS = 20000, STOP_MS = 3000, RETRY_MS = 10000;
    constexpr uint32_t SETUP_MS = 10 * 60 * 1000, RESTART_DELAY_MS = 8000;
    int hex(char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; }
    bool decode(const char *input, char *out, size_t capacity)
    {
        const size_t size = std::strlen(input);
        if (size % 2 || size / 2 >= capacity) return false;
        for (size_t i = 0; i < size; i += 2)
        {
            const int a = hex(input[i]), b = hex(input[i + 1]);
            if (a < 0 || b < 0 || !(a || b)) return false;
            out[i / 2] = static_cast<char>(a * 16 + b);
        }
        out[size / 2] = 0;
        return true;
    }
}

bool WifiCredentials::valid() const
{
    if (!ssid[0] || strnlen(ssid, sizeof(ssid)) >= sizeof(ssid)) return false;
    const size_t length = strnlen(password, sizeof(password));
    if (!length) return true;
    if (length < 8 || length > 64) return false;
    for (size_t i = 0; i < length; ++i)
        if (length == 64 && hex(password[i]) < 0) return false;
    return true;
}

void WifiScanSnapshot::add(const char *ssid, int8_t rssi, bool open)
{
    if (!ssid || !ssid[0] || !SdDirectory::validText(ssid, 33)) return;
    size_t index = 0;
    while (index < count && (std::strcmp(networks[index].ssid, ssid) || networks[index].open != open)) ++index;
    if (index < count && networks[index].rssi >= rssi) return;
    if (index == count)
    {
        if (count == CAPACITY)
        {
            limited = true;
            if (rssi <= networks[count - 1].rssi) return;
            index = count - 1;
        }
        else ++count;
    }
    std::snprintf(networks[index].ssid, sizeof(networks[index].ssid), "%s", ssid);
    networks[index].rssi = rssi;
    networks[index].open = open;
    while (index && networks[index].rssi > networks[index - 1].rssi)
    {
        std::swap(networks[index], networks[index - 1]);
        --index;
    }
}

bool WifiWebRequest::parse(char *body)
{
    *this = {};
    char *fields[5] = {body};
    for (unsigned i = 1; i < 5; ++i)
    {
        char *separator = std::strchr(fields[i - 1], '\n');
        if (!separator) return false;
        *separator = 0;
        fields[i] = separator + 1;
    }
    if (std::strchr(fields[4], '\n') || !*fields[0] || std::strlen(fields[0]) > 10) return false;
    uint64_t value = 0;
    for (const char *p = fields[0]; *p; ++p)
    {
        if (*p < '0' || *p > '9') return false;
        value = value * 10 + (*p - '0');
        if (value > UINT32_MAX) return false;
    }
    revision = static_cast<uint32_t>(value);
    if (std::strlen(fields[1]) != 32) return false;
    for (const char *p = fields[1]; *p; ++p) if (hex(*p) < 0) return false;
    std::memcpy(token, fields[1], 33);
    if (std::strcmp(fields[2], "0") && std::strcmp(fields[2], "1")) return false;
    if (!decode(fields[3], credentials.ssid, sizeof(credentials.ssid)) || !decode(fields[4], credentials.password, sizeof(credentials.password))) return false;
    return (fields[2][0] == '1') == (credentials.password[0] == 0) && credentials.valid() &&
           SdDirectory::validText(credentials.ssid, sizeof(credentials.ssid)) && SdDirectory::validText(credentials.password, sizeof(credentials.password));
}

void WifiWorkflow::begin(uint32_t now)
{
    if (!m_port.readStationMac(m_status.stationMac)) m_status.stationMac[0] = 0;
    m_status.saved = m_port.load(m_saved) && m_saved.valid();
    if (m_status.saved) attempt(now);
    else { m_saved = {}; setup(true, now); }
}

void WifiWorkflow::attempt(uint32_t now)
{
    m_port.stopStation();
    m_status.state = WifiSnapshot::State::Connecting;
    m_status.ip[0] = 0;
    m_phase = Phase::Stopping;
    m_since = now;
}

bool WifiWorkflow::configure(const WifiCredentials &profile, uint32_t revision, const char *token, uint32_t now)
{
    if (busy() || revision != m_status.revision || !profile.valid() || !token || std::strlen(token) > 32) return false;
    m_candidate = profile;
    m_testing = true;
    ++m_status.revision;
    std::snprintf(m_status.request, sizeof(m_status.request), "%s", token);
    m_status.result = WifiSnapshot::Result::Testing;
    attempt(now);
    return true;
}

void WifiWorkflow::setup(bool enable, uint32_t now)
{
    if (m_status.restartPending) return;
    if (enable)
    {
        if (!m_status.setupActive) m_status.setupActive = m_port.openSetup(m_status);
        m_status.setupError = !m_status.setupActive;
        if (m_status.setupActive) m_setupDeadline = now + SETUP_MS;
    }
    else if (m_status.setupActive)
    {
        // Bei einem fehlgeschlagenen Abschalten bleibt die Anzeige wahrheitsgemäß aktiv.
        if (!m_port.closeSetup()) { m_status.setupError = true; return; }
        m_status.setupActive = false;
        m_status.setupError = false;
        std::memset(m_status.setupPassword, 0, sizeof(m_status.setupPassword));
        m_status.setupSsid[0] = m_status.setupIp[0] = 0;
        m_status.setupSeconds = 0;
    }
}

void WifiWorkflow::fail(WifiSnapshot::Result result, uint32_t now)
{
    if (m_testing)
    {
        m_status.result = result;
        m_testing = false;
        wifiErase(&m_candidate, sizeof(m_candidate));
        if (m_status.setupActive) m_setupDeadline = now + SETUP_MS;
        if (m_status.saved) { attempt(now); return; }
    }
    m_port.stopStation();
    m_status.ip[0] = 0;
    m_status.state = m_status.saved ? WifiSnapshot::State::Retry : WifiSnapshot::State::Setup;
    m_phase = m_status.saved ? Phase::Retry : Phase::Idle;
    m_since = now;
}

void WifiWorkflow::tick(uint32_t now, bool allowConnection)
{
    // Nach bestätigtem Speichern bleibt der AP bis zum Neustart für die Browserantwort offen.
    if (m_status.restartPending)
    {
        const int32_t remaining = static_cast<int32_t>(m_restartDeadline - now);
        m_status.restartSeconds = remaining > 0 ? static_cast<uint8_t>((remaining + 999) / 1000) : 0;
        return;
    }
    if (m_status.setupActive)
    {
        const int32_t remaining = static_cast<int32_t>(m_setupDeadline - now);
        m_status.setupSeconds = remaining > 0 ? static_cast<uint16_t>((remaining + 999) / 1000) : 0;
        // Ein laufender Verbindungsversuch behält den Einrichtungszugang bis zum Ergebnis.
        if (remaining <= 0 && !m_testing) setup(false, now);
    }
    if (!allowConnection) return;
    if (m_phase == Phase::Stopping)
    {
        if (m_port.stationStopped())
        {
            if (!m_port.connect(m_testing ? m_candidate : m_saved)) { fail(WifiSnapshot::Result::ConnectionFailed, now); return; }
            m_phase = Phase::Connecting;
            m_since = now;
        }
        else if (now - m_since >= STOP_MS) fail(WifiSnapshot::Result::ConnectionFailed, now);
        return;
    }
    if (m_phase == Phase::Connecting || m_phase == Phase::Online)
    {
        if (m_port.freshIp(m_status.ip))
        {
            m_status.state = WifiSnapshot::State::Connected;
            m_phase = Phase::Online;
            if (m_testing)
            {
                if (!m_port.save(m_candidate)) { fail(WifiSnapshot::Result::StorageFailed, now); return; }
                m_saved = m_candidate;
                wifiErase(&m_candidate, sizeof(m_candidate));
                m_status.saved = true;
                m_status.result = WifiSnapshot::Result::Saved;
                m_testing = false;
                if (m_status.setupActive)
                {
                    m_status.restartPending = true;
                    m_status.restartSeconds = RESTART_DELAY_MS / 1000;
                    m_restartDeadline = now + RESTART_DELAY_MS;
                }
            }
        }
        else if (m_phase == Phase::Online || now - m_since >= ATTEMPT_MS) fail(WifiSnapshot::Result::ConnectionFailed, now);
    }
    else if (m_phase == Phase::Retry && now - m_since >= RETRY_MS) attempt(now);
}
