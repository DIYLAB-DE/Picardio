#ifndef PICARDIO_WIFI_CONFIGURATION_H
#define PICARDIO_WIFI_CONFIGURATION_H

#include <cstddef>
#include <cstdint>

/** @brief Löscht kurzlebige Zugangsdaten auch bei optimierten Builds. */
inline void wifiErase(void *memory, size_t size)
{
    volatile uint8_t *bytes = static_cast<volatile uint8_t *>(memory);
    while (size--) *bytes++ = 0;
}

/** @brief Ein Profil ausschließlich für Arbeitsspeicher und Geräte-NVS. */
struct WifiCredentials
{
    char ssid[33] = {};
    char password[65] = {};
    /** @brief Prüft die Bytegrenzen von SSID und Passwort. Ein leeres Passwort erlaubt ein offenes Netz, 64 Zeichen müssen hexadezimal sein. */
    bool valid() const;
};

/** @brief Kopierter Zustand. setupPassword darf ausschließlich die Geräteanzeige verwenden. */
struct WifiSnapshot
{
    enum class State : uint8_t { Setup, Connecting, Connected, Retry, Error };
    enum class Result : uint8_t { None, Testing, Saved, ConnectionFailed, StorageFailed };
    State state = State::Setup;
    char ip[16] = {};
    char stationMac[18] = {}; ///< MAC für die Anmeldung am WLAN, unabhängig vom Einrichtungs-AP
    bool saved = false;
    Result result = Result::None;
    uint32_t revision = 0;
    char request[33] = {};
    bool setupActive = false;
    bool setupError = false;
    uint16_t setupSeconds = 0;
    bool restartPending = false;
    uint8_t restartSeconds = 0;
    char setupSsid[24] = {};
    char setupPassword[9] = {};
    char setupIp[16] = {};
};

/** @brief Begrenzter Browserauftrag ohne stille Kürzung. */
struct WifiWebRequest
{
    WifiCredentials credentials;
    uint32_t revision = 0;
    char token[33] = {};
    /** @brief Liest Revision, Kennung, Offen-Bestätigung und zwei Hexfelder. */
    bool parse(char *body);
};

/** @brief Begrenzte, nach Empfangsstärke sortierte Kopie der gefundenen WLANs. */
struct WifiScanSnapshot
{
    enum class State : uint8_t { Idle, Scanning, Ready, Failed };
    struct Network { char ssid[33] = {}; int8_t rssi = 0; bool open = false; };
    static constexpr size_t CAPACITY = 20;
    State state = State::Idle;
    uint32_t revision = 0;
    uint8_t count = 0;
    bool limited = false;
    Network networks[CAPACITY];
    /** @brief Fasst gleiche SSIDs mit gleicher Verschlüsselungsart zusammen und behält die stärksten Netze. */
    void add(const char *ssid, int8_t rssi, bool open);
};

/** @brief Hardwaregrenze der produktiven WLAN-Zustandslogik, nur der Worker ruft sie auf. */
class WifiPort
{
public:
    virtual ~WifiPort() = default;
    /** @brief Liest die Client-MAC vor dem ersten Verbindungsversuch, bei Fehler bleibt sie leer. */
    virtual bool readStationMac(char (&mac)[18]) = 0;
    /** @brief Lädt ausschließlich bestätigte Profildaten. */
    virtual bool load(WifiCredentials &profile) = 0;
    /** @brief Speichert und prüft ein bereits verbundenes Profil. */
    virtual bool save(const WifiCredentials &profile) = 0;
    /** @brief Schaltet den Client für eine bestätigte Ereignisschranke ab. */
    virtual void stopStation() = 0;
    /** @brief Prüft die bestätigte Stoppschranke ohne Wartezeit. */
    virtual bool stationStopped() = 0;
    /** @brief Startet einen Clientversuch nach bestätigtem Stopp. */
    virtual bool connect(const WifiCredentials &profile) = 0;
    /** @brief Bestätigt passende Assoziation und frisches IPv4-Ereignis. */
    virtual bool freshIp(char (&ip)[16]) = 0;
    /** @brief Öffnet einen befristeten WPA2-Zugang mit neuem Zufallsschlüssel. */
    virtual bool openSetup(WifiSnapshot &status) = 0;
    /** @brief Schaltet den Zugangspunkt ohne offene Zwischenkonfiguration ab. */
    virtual bool closeSetup() = 0;
};

/** @brief Nicht blockierende Zustandsübergänge, Zeitgrenzen, Profilrückfall und AP-Lebenszyklus. */
class WifiWorkflow
{
public:
    /** @brief Verknüpft die Zustandslogik mit dem alleinigen Hardwarebesitzer. */
    explicit WifiWorkflow(WifiPort &port) : m_port(port) {}
    /** @brief Lädt ein Profil oder öffnet einmalig die befristete Ersteinrichtung. */
    void begin(uint32_t now);
    /** @brief Beginnt genau einen geprüften Auftrag bei passender Revision. */
    bool configure(const WifiCredentials &profile, uint32_t revision, const char *token, uint32_t now);
    /** @brief Öffnet oder beendet den Einrichtungspunkt auf ausdrücklichen Geräteaufruf. */
    void setup(bool enable, uint32_t now);
    /** @brief Führt fällige Schritte außerhalb des Zeichenpfads aus. */
    void tick(uint32_t now, bool allowConnection = true);
    /** @brief Kopierbarer Status ohne direkten Zugriff auf WLAN oder NVS. */
    const WifiSnapshot &snapshot() const { return m_status; }
    /** @brief Ein neuer Profilauftrag ist bis zum Abschluss oder angekündigten Neustart gesperrt. */
    bool busy() const { return m_testing || m_status.restartPending; }
private:
    enum class Phase : uint8_t { Idle, Stopping, Connecting, Online, Retry };
    void attempt(uint32_t now);
    void fail(WifiSnapshot::Result result, uint32_t now);
    WifiPort &m_port;
    WifiCredentials m_saved, m_candidate;
    WifiSnapshot m_status;
    Phase m_phase = Phase::Idle;
    bool m_testing = false;
    uint32_t m_since = 0, m_setupDeadline = 0, m_restartDeadline = 0;
};

#endif
