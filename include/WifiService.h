#ifndef PICARDIO_WIFI_SERVICE_H
#define PICARDIO_WIFI_SERVICE_H

#include "WifiConfiguration.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Alle Verbindungs-, Einrichtungs- und NVS-Aktionen gehören ausschließlich diesem Worker. */
class WifiService
{
public:
    /** @brief Startet den Dienst und lädt ein vorhandenes Picardio-Profil. */
    bool begin();
    /** @brief Kompatibler USB-Auftrag. Ein leeres Passwort bedeutet ausdrücklich ein offenes Netz. */
    bool configure(const WifiCredentials &credentials);
    /** @brief Übernimmt einen Browserauftrag nur bei passender Revision und freiem Worker. */
    bool configure(const WifiWebRequest &request);
    /** @brief Beauftragt den zeitlich begrenzten Einrichtungszugang ausschließlich vom Gerät. */
    bool requestSetup(bool enable);
    /** @brief Beauftragt eine asynchrone Netzsuche ausschließlich bei aktivem Einrichtungszugang. */
    bool requestScan();
    /** @brief Kopiert die begrenzte Netzliste ohne Zugriff auf den WLAN-Treiber. */
    WifiScanSnapshot scanSnapshot() const;
    /** @brief Kopiert den Status. Den Einrichtungsschlüssel ausschließlich am Gerät anzeigen. */
    WifiSnapshot snapshot() const;
private:
    static void task(void *context);
    void run();
    QueueHandle_t m_requests = nullptr, m_status = nullptr, m_scans = nullptr;
    std::atomic<bool> m_busy{true};
    std::atomic<int> m_setupRequest{0};
    std::atomic<bool> m_scanRequest{false};
};

#endif
