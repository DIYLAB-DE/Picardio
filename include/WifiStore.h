#ifndef PICARDIO_WIFI_STORE_H
#define PICARDIO_WIFI_STORE_H
#include "WifiConfiguration.h"

/** @brief Zwei NVS-Profilplätze. Der bisherige Platz bleibt beim Schreiben erhalten. */
class WifiStore
{
public:
    /** @brief Lädt den aktivierten Speicherplatz oder als Rückfall das Profil unter wifi-v1. */
    bool load(WifiCredentials &profile);
    /** @brief Schreibt und prüft den inaktiven Platz vor bestätigter Aktivierung. */
    bool save(const WifiCredentials &profile);
private:
    uint8_t m_slot = 0;
};
#endif
