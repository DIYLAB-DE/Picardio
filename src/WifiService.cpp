#include "WifiService.h"
#include "WifiStore.h"
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_random.h>
#include <freertos/task.h>
#include <cstring>
#include <cstdio>

namespace
{
    class EspWifiPort final : public WifiPort
    {
    public:
        ~EspWifiPort() override
        {
            if (m_stopHandler) esp_event_handler_instance_unregister(WIFI_EVENT, WIFI_EVENT_STA_STOP, m_stopHandler);
            if (m_ipHandler) esp_event_handler_instance_unregister(IP_EVENT, IP_EVENT_STA_GOT_IP, m_ipHandler);
        }
        bool begin()
        {
            WiFi.persistent(false);
            WiFi.setHostname("picardio");
            // STA_START übernimmt die Vorgabe, ohne mit einem späteren setSleep-Aufruf zu konkurrieren.
            WiFi.setSleep(false);
            if (!WiFi.mode(WIFI_STA)) return false;
            // WiFi.mode richtet zuerst den ESP-IDF-Ereigniskanal ein. Noch wurde kein Profil verbunden.
            if (esp_event_handler_instance_register(WIFI_EVENT, WIFI_EVENT_STA_STOP, event, this, &m_stopHandler) != ESP_OK ||
                esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event, this, &m_ipHandler) != ESP_OK) return false;
            WiFi.setAutoReconnect(false);
            return true;
        }
        bool readStationMac(char (&output)[18]) override
        {
            output[0] = 0;
            uint8_t mac[6] = {};
            if (esp_wifi_get_mac(WIFI_IF_STA, mac) != ESP_OK) return false;
            std::snprintf(output, sizeof(output), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
            return true;
        }
        bool load(WifiCredentials &profile) override { return m_store.load(profile); }
        bool save(const WifiCredentials &profile) override { return m_store.save(profile); }
        void stopStation() override
        {
            m_armed.store(false);
            m_eventIp.store(0);
            if (WiFi.getMode() & WIFI_STA)
            {
                m_waitingStop.store(true);
                WiFi.enableSTA(false);
            }
        }
        bool stationStopped() override { return !m_waitingStop.load(); }
        bool connect(const WifiCredentials &profile) override
        {
            std::memcpy(m_ssid, profile.ssid, sizeof(m_ssid));
            m_eventIp.store(0);
            m_armed.store(true);
            const auto result = WiFi.begin(profile.ssid, profile.password);
            return result != WL_CONNECT_FAILED;
        }
        bool freshIp(char (&output)[16]) override
        {
            const auto ip = WiFi.localIP();
            wifi_ap_record_t ap{};
            // STA_STOP wurde im selben Ereigniskanal bestätigt, bevor ein neuer Versuch scharfgeschaltet wurde.
            // Zusätzlich müssen Ereignis-IP, aktuelle IP und tatsächlich assoziierte SSID übereinstimmen.
            if (!m_armed.load() || !m_eventIp.load() || m_eventIp.load() != static_cast<uint32_t>(ip) || WiFi.status() != WL_CONNECTED ||
                esp_wifi_sta_get_ap_info(&ap) != ESP_OK || std::memcmp(ap.ssid, m_ssid, std::strlen(m_ssid)) ||
                strnlen(reinterpret_cast<const char *>(ap.ssid), sizeof(ap.ssid)) != std::strlen(m_ssid)) return false;
            std::snprintf(output, sizeof(output), "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
            return true;
        }
        bool openSetup(WifiSnapshot &status) override
        {
            // Nach abgelaufener Ersteinrichtung kann der Funk vollständig aus sein.
            if (WiFi.getMode() == 0 && !WiFi.mode(WIFI_STA)) return false;
            uint8_t mac[6] = {};
            if (esp_wifi_get_mac(WIFI_IF_STA, mac) != ESP_OK) return false;
            std::snprintf(status.setupSsid, sizeof(status.setupSsid), "Picardio-%02X%02X%02X", mac[3], mac[4], mac[5]);
            // Funk ist bereits aktiv. esp_random liefert damit den hardwaregestützten Zufallsstrom.
            constexpr char alphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
            for (size_t i = 0; i < sizeof(status.setupPassword) - 1; ++i) status.setupPassword[i] = alphabet[esp_random() % (sizeof(alphabet) - 1)];
            status.setupPassword[sizeof(status.setupPassword) - 1] = 0;
            const bool ok = WiFi.softAP(status.setupSsid, status.setupPassword, 1, 0, 2, false, WIFI_AUTH_WPA2_PSK) &&
                            WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
            if (!ok)
            {
                WiFi.enableAP(false);
                std::memset(status.setupPassword, 0, sizeof(status.setupPassword));
                status.setupSsid[0] = status.setupIp[0] = 0;
                return false;
            }
            std::snprintf(status.setupIp, sizeof(status.setupIp), "192.168.4.1");
            return true;
        }
        bool closeSetup() override { return WiFi.enableAP(false); }
    private:
        static void event(void *context, esp_event_base_t base, int32_t id, void *data)
        {
            auto &self = *static_cast<EspWifiPort *>(context);
            if (base == WIFI_EVENT && id == WIFI_EVENT_STA_STOP) self.m_waitingStop.store(false);
            if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP && self.m_armed.load())
                self.m_eventIp.store(static_cast<ip_event_got_ip_t *>(data)->ip_info.ip.addr);
        }
        esp_event_handler_instance_t m_stopHandler = nullptr, m_ipHandler = nullptr;
        WifiStore m_store;
        std::atomic<bool> m_waitingStop{false}, m_armed{false};
        std::atomic<uint32_t> m_eventIp{0};
        char m_ssid[33] = {};
    };
}

bool WifiService::begin()
{
    if (m_requests || m_status) return false;
    m_requests = xQueueCreate(1, sizeof(WifiWebRequest));
    m_status = xQueueCreate(1, sizeof(WifiSnapshot));
    m_scans = xQueueCreate(1, sizeof(WifiScanSnapshot));
    if (m_requests && m_status && m_scans && xTaskCreatePinnedToCore(task, "picardio-wifi", 6144, this, 1, nullptr, 0) == pdPASS) return true;
    if (m_requests) vQueueDelete(m_requests);
    if (m_status) vQueueDelete(m_status);
    if (m_scans) vQueueDelete(m_scans);
    m_requests = m_status = m_scans = nullptr;
    return false;
}

bool WifiService::configure(const WifiCredentials &credentials)
{
    WifiWebRequest request;
    request.credentials = credentials;
    request.revision = snapshot().revision;
    const bool accepted = configure(request);
    wifiErase(&request, sizeof(request));
    return accepted;
}

bool WifiService::configure(const WifiWebRequest &request)
{
    if (!m_requests || !request.credentials.valid()) return false;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return false;
    if (request.revision == snapshot().revision && xQueueSend(m_requests, &request, 0) == pdPASS) return true;
    m_busy.store(false);
    return false;
}

bool WifiService::requestSetup(bool enable)
{
    const auto status = snapshot();
    if (!m_requests || status.restartPending || status.state == WifiSnapshot::State::Error || (!enable && m_busy.load())) return false;
    int empty = 0;
    return m_setupRequest.compare_exchange_strong(empty, enable ? 1 : -1);
}

bool WifiService::requestScan()
{
    const auto status = snapshot();
    if (!m_scans || !status.setupActive || status.state == WifiSnapshot::State::Connecting || status.state == WifiSnapshot::State::Error) return false;
    bool idle = false;
    if (!m_busy.compare_exchange_strong(idle, true)) return false;
    m_scanRequest.store(true);
    return true;
}

WifiScanSnapshot WifiService::scanSnapshot() const
{
    WifiScanSnapshot result;
    if (!m_scans) result.state = WifiScanSnapshot::State::Failed;
    else xQueuePeek(m_scans, &result, 0);
    return result;
}

WifiSnapshot WifiService::snapshot() const
{
    WifiSnapshot result;
    if (!m_status) result.state = WifiSnapshot::State::Error;
    else xQueuePeek(m_status, &result, 0);
    return result;
}

void WifiService::task(void *context) { static_cast<WifiService *>(context)->run(); vTaskDelete(nullptr); }

void WifiService::run()
{
    EspWifiPort port;
    if (!port.begin())
    {
        WifiSnapshot status;
        status.state = WifiSnapshot::State::Error;
        xQueueOverwrite(m_status, &status);
        return;
    }
    WifiWorkflow workflow(port);
    workflow.begin(millis());
    xQueueOverwrite(m_status, &workflow.snapshot());
    WifiScanSnapshot scan;
    xQueueOverwrite(m_scans, &scan);
    uint32_t scanStarted = 0;
    m_busy.store(false);
    for (;;)
    {
        const uint32_t now = millis();
        const int setup = m_setupRequest.exchange(0);
        if (setup) workflow.setup(setup > 0, now);
        if (m_scanRequest.exchange(false))
        {
            const uint32_t revision = scan.revision + 1;
            scan = {};
            scan.revision = revision;
            scanStarted = now;
            scan.state = workflow.snapshot().setupActive && !workflow.busy() &&
                         WiFi.scanNetworks(true, false, false, 150) != WIFI_SCAN_FAILED ?
                         WifiScanSnapshot::State::Scanning : WifiScanSnapshot::State::Failed;
            xQueueOverwrite(m_scans, &scan);
            if (scan.state == WifiScanSnapshot::State::Failed) m_busy.store(false);
        }
        if (scan.state == WifiScanSnapshot::State::Scanning)
        {
            const int count = WiFi.scanComplete();
            if (count != WIFI_SCAN_RUNNING || now - scanStarted >= 8000 || !workflow.snapshot().setupActive)
            {
                scan.state = count >= 0 && workflow.snapshot().setupActive ? WifiScanSnapshot::State::Ready : WifiScanSnapshot::State::Failed;
                if (scan.state == WifiScanSnapshot::State::Ready)
                    for (int i = 0; i < count; ++i)
                        if (const auto *record = static_cast<const wifi_ap_record_t *>(WiFi.getScanInfoByIndex(i)))
                            scan.add(reinterpret_cast<const char *>(record->ssid), record->rssi, record->authmode == WIFI_AUTH_OPEN);
                if (count == WIFI_SCAN_RUNNING) esp_wifi_scan_stop();
                WiFi.scanDelete();
                xQueueOverwrite(m_scans, &scan);
                m_busy.store(false);
            }
        }
        WifiWebRequest request;
        const bool received = xQueueReceive(m_requests, &request, 0) == pdPASS;
        if (received)
        {
            workflow.configure(request.credentials, request.revision, request.token, now);
            wifiErase(&request, sizeof(request));
        }
        const bool wasBusy = workflow.busy();
        // Während der Suche keine neue STA-Verbindung starten. Die AP-Frist läuft unabhängig weiter.
        workflow.tick(now, scan.state != WifiScanSnapshot::State::Scanning);
        xQueueOverwrite(m_status, &workflow.snapshot());
        if ((received || wasBusy) && !workflow.busy()) m_busy.store(false);
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}
