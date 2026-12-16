#ifndef PICARDIO_WEB_SERVICE_H
#define PICARDIO_WEB_SERVICE_H

#include "LanguageService.h"
#include "BrightnessService.h"
#include "WebScreenshot.h"
#include "RadioController.h"
#include "SdController.h"
#include "WifiService.h"
#include "WebProtocol.h"
#include <esp_http_server.h>

/** @brief HTTP im eigenen Task, Controllerzugriffe ausschließlich durch poll() in der Hauptschleife. */
class WebService
{
public:
    /** @brief Verknüpft vorhandene Dienste, ohne Netzwerk- oder Dateizugriffe. */
    WebService(WifiService &wifi, RadioService &audio, RadioController &radio, StationService &stations, SdService &sd, SdController &player, LanguageService &language, BrightnessService &brightness, WebScreenshot &screenshot)
        : m_wifi(wifi), m_audio(audio), m_radio(radio), m_stations(stations), m_sd(sd), m_player(player), m_language(language), m_brightness(brightness), m_screenshot(screenshot) {}
    /** @brief Reserviert einmalige Puffer und startet den Server nach dem ersten WLAN-Bezug. */
    bool begin();
    /** @brief Führt einen Webbefehl aus, kopiert freigegebene Bilddaten und veröffentlicht Zustände. Nur Hauptschleife, null sperrt die Aufnahme. */
    void poll(uint32_t now, const void *permittedFrame);

private:
    struct Request { WebProtocol::Command command; uint32_t id, deadline; };
    struct Reply { uint32_t id; bool accepted; };
    struct Controls
    {
        uint32_t selectedIdentity = 0;
        bool favorites = false;
        uint16_t trackCount = 0, trackIndex = 0;
        SdController::RepeatMode repeat = SdController::RepeatMode::Off;
        bool shuffle = false;
        SdController::FolderState folder = SdController::FolderState::None;
        char selectedFile[128] = {};
    };
    static void startTask(void *context);
    static esp_err_t handle(httpd_req_t *request);
    esp_err_t serve(httpd_req_t *request);
    esp_err_t state(httpd_req_t *request, bool setup);
    esp_err_t stations(httpd_req_t *request);
    esp_err_t editStation(httpd_req_t *request);
    esp_err_t replaceStations(httpd_req_t *request, bool reorder);
    esp_err_t configureWifi(httpd_req_t *request);
    esp_err_t scanWifi(httpd_req_t *request);
    esp_err_t files(httpd_req_t *request);
    esp_err_t command(httpd_req_t *request, bool languageOnly);
    esp_err_t upload(httpd_req_t *request);
    esp_err_t cover(httpd_req_t *request);
    SdCoverFrame currentCover(const RadioSnapshot &audio, const SdSnapshot &card) const;
    esp_err_t screenshot(httpd_req_t *request);
    esp_err_t cancelUpload(httpd_req_t *request);
    esp_err_t sendJson(httpd_req_t *request, const WebJson &json);
    esp_err_t error(httpd_req_t *request, const char *status, const char *key);
    bool authorized(httpd_req_t *request) const;
    bool execute(const WebProtocol::Command &command);
    WifiService &m_wifi;
    RadioService &m_audio;
    RadioController &m_radio;
    StationService &m_stations;
    SdService &m_sd;
    SdController &m_player;
    LanguageService &m_language;
    BrightnessService &m_brightness;
    WebScreenshot &m_screenshot;
    QueueHandle_t m_requests = nullptr, m_replies = nullptr, m_controls = nullptr;
    httpd_handle_t m_server = nullptr;
    char *m_json = nullptr;
    Station *m_stationScratch = nullptr;
    char m_key[33] = {};
    uint32_t m_nextId = 0, m_lastSnapshot = 0;
    static constexpr size_t JSON_CAPACITY = 65536;
    static constexpr size_t WORK_CAPACITY = CoverImage::WEB_SIZE * CoverImage::WEB_SIZE * sizeof(uint16_t);
    static_assert(WORK_CAPACITY >= JSON_CAPACITY, "HTTP-Arbeitspuffer muss JSON und Webcover aufnehmen");
};

#endif
