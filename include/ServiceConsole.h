#ifndef PICARDIO_SERVICE_CONSOLE_H
#define PICARDIO_SERVICE_CONSOLE_H

#include "WifiService.h"
#include "SdService.h"
#include "RadioController.h"
#include "SdController.h"

/** @brief USB-Diagnose und Dienststeuerung mit begrenztem Eingabepuffer. Eingaben werden nicht zurückgesendet. */
class ServiceConsole
{
public:
    /** @brief Bindet WLAN-Einrichtung, Kartenprüfung und Radio an den Diagnosekanal. */
    ServiceConsole(WifiService &wifi, SdService &sd, RadioController &radio, StationService &stations, SdController &player)
        : m_wifi(wifi), m_sd(sd), m_radio(radio), m_stations(stations), m_player(player) {}
    /** @brief Verarbeitet höchstens 64 Eingabebytes je Aufruf ohne Wartezeit. */
    void poll(uint32_t now);
    /** @brief Holt eine ausdrücklich über USB angeforderte Bildschirmkopie einmalig ab. */
    bool takeCaptureRequest();

private:
    void execute();
    static bool decode(const char *hex, char *output, size_t capacity);
    WifiService &m_wifi;
    SdService &m_sd;
    RadioController &m_radio;
    StationService &m_stations;
    SdController &m_player;
    char m_line[280] = {};
    size_t m_length = 0;
    uint32_t m_lastByte = 0;
    bool m_overflow = false;
    bool m_captureRequested = false;
};

#endif
