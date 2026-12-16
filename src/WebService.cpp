#include "WebService.h"
#include "WebAssets.h"
#include "StringUtils.h"
#include "StationListTransfer.h"
#include <new>
#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_random.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <lwip/sockets.h>

bool WebService::begin()
{
    m_requests = xQueueCreate(4, sizeof(Request));
    m_replies = xQueueCreate(1, sizeof(Reply));
    m_controls = xQueueCreate(1, sizeof(Controls));
    m_json = static_cast<char *>(heap_caps_malloc(WORK_CAPACITY, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    m_stationScratch = static_cast<Station *>(heap_caps_malloc(MAX_STATIONS * sizeof(Station), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (m_stationScratch) new (m_stationScratch) Station[MAX_STATIONS]{};
    for (unsigned i = 0; i < 4; ++i) std::snprintf(m_key + i * 8, 9, "%08lx", static_cast<unsigned long>(esp_random()));
    if (m_requests && m_replies && m_controls && m_json && m_stationScratch && xTaskCreatePinnedToCore(startTask, "picardio-web", 4096, this, 1, nullptr, 0) == pdPASS) return true;
    if (m_requests) vQueueDelete(m_requests);
    if (m_replies) vQueueDelete(m_replies);
    if (m_controls) vQueueDelete(m_controls);
    free(m_stationScratch);
    m_stationScratch = nullptr;
    free(m_json);
    m_json = nullptr;
    m_requests = m_replies = m_controls = nullptr;
    return false;
}

void WebService::startTask(void *context)
{
    auto &self = *static_cast<WebService *>(context);
    while (!self.m_server)
    {
        if (self.m_wifi.snapshot().state == WifiSnapshot::State::Connected || self.m_wifi.snapshot().setupActive)
        {
            httpd_config_t config = HTTPD_DEFAULT_CONFIG();
            config.stack_size = 8192;
            config.core_id = 0;
            config.max_uri_handlers = 6;
            config.max_open_sockets = 4;
            config.lru_purge_enable = true;
            config.recv_wait_timeout = 3;
            config.send_wait_timeout = 3;
            config.max_req_hdr_len = 2048;
            config.uri_match_fn = httpd_uri_match_wildcard;
            if (httpd_start(&self.m_server, &config) == ESP_OK)
            {
                httpd_uri_t get{};
                get.uri = "/*"; get.method = HTTP_GET; get.handler = handle; get.user_ctx = &self;
                httpd_uri_t post = get;
                post.method = HTTP_POST;
                if (httpd_register_uri_handler(self.m_server, &get) != ESP_OK || httpd_register_uri_handler(self.m_server, &post) != ESP_OK)
                {
                    httpd_stop(self.m_server);
                    self.m_server = nullptr;
                }
                else Serial.println("WEB bereit, HTTP Port 80");
            }
        }
        if (!self.m_server) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    vTaskDelete(nullptr);
}

void WebService::poll(uint32_t now, const void *permittedFrame)
{
    m_screenshot.poll(permittedFrame);
    if (!m_requests) return;
    Request request;
    if (xQueueReceive(m_requests, &request, 0) == pdPASS)
    {
        const Reply reply{request.id, static_cast<int32_t>(request.deadline - now) > 0 && execute(request.command)};
        xQueueOverwrite(m_replies, &reply);
    }
    if (now - m_lastSnapshot < 100) return;
    m_lastSnapshot = now;
    Controls value;
    value.selectedIdentity = m_radio.selectedIdentity();
    value.favorites = m_radio.favoritesOnly();
    value.trackCount = m_player.count();
    value.trackIndex = m_player.current();
    value.repeat = m_player.repeatMode();
    value.shuffle = m_player.shuffle();
    value.folder = m_player.folderState();
    if (const auto *selected = m_player.selected()) stringutils::safeCopyUtf8(value.selectedFile, selected->name);
    xQueueOverwrite(m_controls, &value);
}

bool WebService::execute(const WebProtocol::Command &c)
{
    using A = WebProtocol::Action;
    using R = RadioController::Action;
    using S = SdController::Action;
    switch (c.action)
    {
    case A::RadioPlay: return m_radio.request(R::Play);
    case A::RadioStop: return m_radio.request(R::Stop);
    case A::RadioPrevious: return m_radio.request(R::Previous);
    case A::RadioNext: return m_radio.request(R::Next);
    case A::Quieter: return m_radio.request(R::Quieter);
    case A::Louder: return m_radio.request(R::Louder);
    case A::Station: return m_radio.select(c.first);
    case A::Favorite: return m_radio.setFavorite(c.first, c.second);
    case A::Filter: m_radio.setFavoritesOnly(c.first); return true;
    case A::SdOpen: return m_player.openBrowser();
    case A::SdParent: return m_player.parent();
    case A::SdSelect: return m_player.select(c.first, c.second);
    case A::SdFolder: return m_player.playFolder(c.first, c.second);
    case A::SdPlay: return m_player.request(S::PlayPause);
    case A::SdStop: return m_player.request(S::Stop);
    case A::SdPrevious: return m_player.request(S::Previous);
    case A::SdNext: return m_player.request(S::Next);
    case A::Language: return m_language.request(static_cast<Language>(c.first));
    case A::Brightness: return m_brightness.request(c.first);
    case A::SdRepeat: return m_player.setRepeatMode(static_cast<SdController::RepeatMode>(c.first));
    case A::SdShuffle: return m_player.setShuffle(c.first == 1);
    }
    return false;
}

esp_err_t WebService::handle(httpd_req_t *request) { return static_cast<WebService *>(request->user_ctx)->serve(request); }

bool WebService::authorized(httpd_req_t *request) const
{
    char key[sizeof(m_key)];
    return httpd_req_get_hdr_value_str(request, "X-Picardio-Key", key, sizeof(key)) == ESP_OK && !std::strcmp(key, m_key);
}

esp_err_t WebService::error(httpd_req_t *request, const char *status, const char *key)
{
    httpd_resp_set_status(request, status);
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"error\":"); json.string(key); json.raw("}");
    return sendJson(request, json);
}

esp_err_t WebService::sendJson(httpd_req_t *request, const WebJson &json)
{
    httpd_resp_set_type(request, "application/json; charset=utf-8");
    if (!json.size()) return httpd_resp_send_err(request, HTTPD_500_INTERNAL_SERVER_ERROR, "WebBusy");
    return httpd_resp_send(request, m_json, json.size());
}

esp_err_t WebService::serve(httpd_req_t *request)
{
    httpd_resp_set_hdr(request, "Cache-Control", "no-store");
    httpd_resp_set_hdr(request, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(request, "Content-Security-Policy", "default-src 'self'; object-src 'none'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'");
    // Nur die aktuelle Geräteadresse und der lokale Hostname sind gültige HTTP-Ziele.
    char host[80];
    if (httpd_req_get_hdr_value_str(request, "Host", host, sizeof(host)) != ESP_OK) return error(request, "403 Forbidden", "WebDenied");
    char *port = std::strchr(host, ':');
    if (port) { if (std::strcmp(port, ":80")) return error(request, "403 Forbidden", "WebDenied"); *port = 0; }
    const auto network = m_wifi.snapshot();
    if (std::strcmp(host, network.ip) && (!network.setupActive || std::strcmp(host, network.setupIp)) && std::strcmp(host, "picardio") && std::strcmp(host, "picardio.local")) return error(request, "403 Forbidden", "WebDenied");
    sockaddr_storage local{};
    socklen_t localSize = sizeof(local);
    char localIp[16] = {};
    if (getsockname(httpd_req_to_sockfd(request), reinterpret_cast<sockaddr *>(&local), &localSize)) return error(request, "403 Forbidden", "WebDenied");
    const void *ipv4 = nullptr;
    if (local.ss_family == AF_INET) ipv4 = &reinterpret_cast<const sockaddr_in *>(&local)->sin_addr;
    else if (local.ss_family == AF_INET6)
    {
        // ESP-IDF nimmt IPv4-Verbindungen auch über einen IPv6-Socket als abgebildete Adresse an.
        const auto *bytes = reinterpret_cast<const uint8_t *>(&reinterpret_cast<const sockaddr_in6 *>(&local)->sin6_addr);
        constexpr uint8_t mappedPrefix[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xff, 0xff};
        if (!std::memcmp(bytes, mappedPrefix, sizeof(mappedPrefix))) ipv4 = bytes + sizeof(mappedPrefix);
    }
    if (!ipv4 || !inet_ntop(AF_INET, ipv4, localIp, sizeof(localIp))) return error(request, "403 Forbidden", "WebDenied");
    const bool setup = network.setupActive && !std::strcmp(localIp, network.setupIp);
    char path[64] = {};
    const size_t pathLength = std::strcspn(request->uri, "?");
    if (pathLength >= sizeof(path)) return error(request, "404 Not Found", "WebNotFound");
    std::memcpy(path, request->uri, pathLength);
    if (!WebProtocol::routeAllowed(setup, request->method == HTTP_POST, path))
    {
        if (request->method == HTTP_POST) httpd_resp_set_hdr(request, "Connection", "close");
        error(request, "403 Forbidden", "WebDenied");
        return ESP_FAIL;
    }
    if (request->method == HTTP_POST)
    {
        // Auch abgewiesene, nicht vollständig gelesene POST-Bodys dürfen nicht als neue Anfrage interpretiert werden.
        httpd_resp_set_hdr(request, "Connection", "close");
        if (!authorized(request)) error(request, "403 Forbidden", "WebDenied");
        else if (!std::strcmp(request->uri, "/api/command")) command(request, setup);
        else if (!std::strcmp(request->uri, "/api/station")) editStation(request);
        else if (!std::strcmp(request->uri, "/api/stations/order")) replaceStations(request, true);
        else if (!std::strcmp(request->uri, "/api/stations/import")) replaceStations(request, false);
        else if (!std::strcmp(request->uri, "/api/wifi")) configureWifi(request);
        else if (!std::strcmp(request->uri, "/api/wifi/scan")) scanWifi(request);
        else if (!std::strcmp(request->uri, "/api/cover")) upload(request);
        else if (!std::strcmp(request->uri, "/api/screenshot")) screenshot(request);
        else if (!std::strcmp(request->uri, "/api/cover/cancel")) cancelUpload(request);
        else error(request, "404 Not Found", "WebNotFound");
        return ESP_FAIL;
    }
    if (!std::strcmp(request->uri, "/api/state")) return state(request, setup);
    if (!std::strcmp(request->uri, "/api/wifi/scan")) return scanWifi(request);
    if (!std::strcmp(request->uri, "/api/stations")) return stations(request);
    if (!std::strcmp(request->uri, "/api/files")) return files(request);
    if (!std::strcmp(request->uri, "/api/cover")) return cover(request);
    if (setup && !std::strcmp(path, "/")) std::strcpy(path, "/setup.html");
    for (const auto &asset : WEB_ASSETS)
        if (!std::strcmp(asset.path, path))
        {
            httpd_resp_set_type(request, asset.type);
            httpd_resp_set_hdr(request, "Content-Encoding", "gzip");
            return httpd_resp_send(request, reinterpret_cast<const char *>(asset.data), asset.size);
        }
    return error(request, "404 Not Found", "WebNotFound");
}

esp_err_t WebService::command(httpd_req_t *request, bool languageOnly)
{
    if (!request->content_len || request->content_len >= 96) return error(request, "400 Bad Request", "WebInvalid");
    char body[96] = {};
    size_t used = 0;
    while (used < request->content_len)
    {
        const int received = httpd_req_recv(request, body + used, request->content_len - used);
        if (received <= 0) return ESP_FAIL;
        used += received;
    }
    Request pending{};
    if (std::strlen(body) != used || !WebProtocol::parse(body, pending.command)) return error(request, "400 Bad Request", "WebInvalid");
    if (languageOnly && pending.command.action != WebProtocol::Action::Language) return error(request, "403 Forbidden", "WebDenied");
    pending.id = ++m_nextId;
    pending.deadline = millis() + 1500;
    xQueueReset(m_replies);
    if (xQueueSend(m_requests, &pending, 0) != pdPASS) return error(request, "503 Service Unavailable", "WebBusy");
    Reply reply{};
    const uint32_t started = millis();
    while (millis() - started < 1800)
    {
        if (xQueueReceive(m_replies, &reply, pdMS_TO_TICKS(50)) == pdPASS && reply.id == pending.id)
        {
            if (!reply.accepted) return error(request, "409 Conflict", "WebRejected");
            httpd_resp_set_status(request, "202 Accepted");
            httpd_resp_set_type(request, "application/json; charset=utf-8");
            return httpd_resp_sendstr(request, "{\"accepted\":true}");
        }
    }
    return error(request, "504 Gateway Timeout", "WebUncertain");
}

esp_err_t WebService::screenshot(httpd_req_t *request)
{
    if (request->content_len) return error(request, "400 Bad Request", "WebInvalid");
    if (!m_screenshot.request(millis())) return error(request, "503 Service Unavailable", "ScreenshotUnavailable");
    while (m_screenshot.state() == WebScreenshot::State::Requested || m_screenshot.state() == WebScreenshot::State::Copying)
    {
        if (m_screenshot.timedOut(millis()))
        {
            m_screenshot.release();
            return error(request, "504 Gateway Timeout", "ScreenshotUnavailable");
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    const auto *frame = m_screenshot.data();
    if (!frame)
    {
        m_screenshot.release();
        return error(request, "409 Conflict", "ScreenshotUnavailable");
    }
    httpd_resp_set_type(request, "application/octet-stream");
    httpd_resp_set_hdr(request, "X-Picardio-Width", "240");
    httpd_resp_set_hdr(request, "X-Picardio-Height", "320");
    httpd_resp_set_hdr(request, "X-Picardio-Format", "RGB565BE");
    const esp_err_t sent = httpd_resp_send(request, reinterpret_cast<const char *>(frame), WebScreenshot::FRAME_BYTES);
    m_screenshot.release();
    return sent;
}

SdCoverFrame WebService::currentCover(const RadioSnapshot &audio, const SdSnapshot &card) const
{
    const auto frame = m_sd.cover();
    if (audio.source != RadioSnapshot::Source::File || !audio.filePath[0] || card.state != SdSnapshot::State::Ready ||
        frame.playback != audio.generation || frame.media != audio.mediaGeneration || frame.media != card.generation)
        return {};
    return frame;
}

esp_err_t WebService::cover(httpd_req_t *request)
{
    char idText[16], revisionText[16];
    uint32_t id, revision;
    if (httpd_req_get_hdr_value_str(request, "X-Picardio-Cover", idText, sizeof(idText)) != ESP_OK || !WebProtocol::number(idText, id) ||
        httpd_req_get_hdr_value_str(request, "X-Picardio-Revision", revisionText, sizeof(revisionText)) != ESP_OK || !WebProtocol::number(revisionText, revision))
        return error(request, "400 Bad Request", "WebInvalid");
    const auto frame = currentCover(m_audio.snapshot(), m_sd.snapshot());
    if (frame.state != SdCoverFrame::State::Ready || frame.id != id || frame.revision != revision)
        return error(request, "409 Conflict", "WebChanged");
    constexpr size_t pixels = CoverImage::WEB_SIZE * CoverImage::WEB_SIZE;
    static_assert(pixels * sizeof(uint16_t) <= WORK_CAPACITY, "Cover überschreitet HTTP-Arbeitspuffer");
    // Derselbe HTTP-Task besitzt den PSRAM-Puffer bis zum Ende der Antwort. Kein SD-Zugriff.
    auto *colors = reinterpret_cast<uint16_t *>(m_json);
    if (!m_sd.copyWebCover(id, revision, colors)) return error(request, "503 Service Unavailable", "WebBusy");
    const auto after = currentCover(m_audio.snapshot(), m_sd.snapshot());
    if (after.state != SdCoverFrame::State::Ready || after.id != id || after.revision != revision)
        return error(request, "409 Conflict", "WebChanged");
    for (size_t i = 0; i < pixels; ++i)
    {
        const uint16_t color = colors[i];
        m_json[i * 2] = static_cast<char>(color >> 8);
        m_json[i * 2 + 1] = static_cast<char>(color & 0xff);
    }
    httpd_resp_set_type(request, "application/octet-stream");
    char dimension[8];
    std::snprintf(dimension, sizeof(dimension), "%u", static_cast<unsigned>(CoverImage::WEB_SIZE));
    httpd_resp_set_hdr(request, "X-Picardio-Width", dimension);
    httpd_resp_set_hdr(request, "X-Picardio-Height", dimension);
    httpd_resp_set_hdr(request, "X-Picardio-Format", "RGB565BE");
    httpd_resp_set_hdr(request, "X-Picardio-Cover", idText);
    httpd_resp_set_hdr(request, "X-Picardio-Revision", revisionText);
    return httpd_resp_send(request, m_json, pixels * sizeof(uint16_t));
}

esp_err_t WebService::state(httpd_req_t *request, bool setup)
{
    Controls controls;
    if (xQueuePeek(m_controls, &controls, 0) != pdPASS) return error(request, "503 Service Unavailable", "WebBusy");
    const auto station = m_stations.snapshot();
    const auto audio = m_audio.snapshot();
    const auto card = m_sd.snapshot();
    const auto browser = m_sd.browser();
    const auto language = m_language.snapshot();
    const bool mappingPending = station.save == StationSnapshot::Save::Saving;
    const auto network = m_wifi.snapshot();
    WebJson json(m_json, JSON_CAPACITY);
    const auto number = [&](const char *name, int64_t value) { json.raw(","); json.string(name); json.raw(":"); json.number(value); };
    const auto string = [&](const char *name, const char *value) { json.raw(","); json.string(name); json.raw(":"); json.string(value); };
    json.raw("{\"key\":"); json.string(m_key);
    number("wifiState", static_cast<unsigned>(network.state)); number("wifiSaved", network.saved);
    number("wifiRevision", network.revision); number("wifiResult", static_cast<unsigned>(network.result));
    string("wifiRequest", network.request); string("wifiIp", network.ip); string("wifiMac", network.stationMac);
    number("wifiSetup", network.setupActive); number("wifiSetupSeconds", network.setupSeconds);
    number("wifiRestart", network.restartPending); number("wifiRestartSeconds", network.restartSeconds);
    number("language", static_cast<unsigned>(language.language)); number("languageState", static_cast<unsigned>(language.state));
    if (setup) { json.raw("}"); return sendJson(request, json); }
    const auto brightness = m_brightness.snapshot();
    number("brightness", brightness.percent); number("brightnessState", static_cast<unsigned>(brightness.state));
    number("brightnessRevision", brightness.revision); number("sdRepeat", static_cast<unsigned>(controls.repeat));
    number("sdShuffle", controls.shuffle);
    number("screenshotAvailable", m_screenshot.state() != WebScreenshot::State::Unavailable);
    number("source", static_cast<unsigned>(audio.source)); number("state", static_cast<unsigned>(audio.state)); number("generation", audio.generation);
    number("volume", audio.volume); number("elapsed", audio.elapsed); number("duration", audio.duration);
    number("selected", mappingPending ? -1 : m_stations.indexForIdentity(controls.selectedIdentity)); number("favorites", controls.favorites); number("playingStation", mappingPending ? -1 : audio.playingStationIndex);
    string("stationName", audio.stationName); string("title", audio.title); string("artist", audio.artist); string("file", audio.filePath);
    number("trackCount", controls.trackCount); number("trackIndex", controls.trackIndex); string("selectedFile", controls.selectedFile);
    number("folderState", static_cast<unsigned>(controls.folder)); number("stationState", static_cast<unsigned>(station.state));
    number("stationRevision", station.revision); number("stationSave", static_cast<unsigned>(station.save));
    number("stationEditId", station.editId); number("stationEditSave", static_cast<unsigned>(station.editSave));
    number("stationLastWasEdit", station.lastWasEdit);
    number("stationListId", station.listId); number("stationListSave", static_cast<unsigned>(station.listSave));
    number("stationIndex", mappingPending ? -1 : audio.stationIndex);
    number("stationMappingPending", mappingPending);
    number("sdState", static_cast<unsigned>(card.state)); number("media", card.generation);
    const auto frame = currentCover(audio, card);
    number("coverState", static_cast<unsigned>(frame.state)); number("coverId", frame.id); number("coverRevision", frame.revision);
    number("browserId", browser.requestId); number("browserState", static_cast<unsigned>(browser.state));
    json.raw(",\"uploadAvailable\":"); json.raw(m_sd.upload() ? "true" : "false");
    if (m_sd.upload())
    {
        const auto upload = m_sd.upload()->snapshot();
        number("uploadId", upload.id); number("uploadPhase", static_cast<unsigned>(upload.phase));
        number("uploadResult", static_cast<unsigned>(upload.result)); number("uploadReceived", upload.received);
        number("uploadExpected", upload.expected); string("uploadFolder", upload.folder);
    }
    json.raw("}");
    const auto after = m_stations.snapshot();
    if (after.revision != station.revision || (after.save == StationSnapshot::Save::Saving) != mappingPending)
        return error(request, "409 Conflict", "WebChanged");
    return sendJson(request, json);
}

esp_err_t WebService::upload(httpd_req_t *request)
{
    auto *upload = m_sd.upload();
    if (!upload) return error(request, "503 Service Unavailable", "WebBusy");
    if (request->content_len < 100 || request->content_len > CoverImage::MAX_BYTES) return error(request, "413 Content Too Large", "WebUploadInvalid");
    char encoded[768], folder[256], mediaText[16], replace[2], type[32];
    uint32_t media;
    if (httpd_req_get_hdr_value_str(request, "X-Picardio-Folder", encoded, sizeof(encoded)) != ESP_OK || !WebProtocol::path(encoded, folder) ||
        !CoverUpload::validFolder(folder) || httpd_req_get_hdr_value_str(request, "X-Picardio-Media", mediaText, sizeof(mediaText)) != ESP_OK ||
        !WebProtocol::number(mediaText, media) || httpd_req_get_hdr_value_str(request, "X-Picardio-Replace", replace, sizeof(replace)) != ESP_OK ||
        (std::strcmp(replace, "0") && std::strcmp(replace, "1")) || httpd_req_get_hdr_value_str(request, "Content-Type", type, sizeof(type)) != ESP_OK || std::strcmp(type, "image/jpeg"))
        return error(request, "400 Bad Request", "WebUploadInvalid");
    if (!m_sd.mediaValid(media)) return error(request, "409 Conflict", "WebUploadCard");
    const uint32_t id = upload->receive(folder, media, request->content_len, replace[0] == '1');
    if (!id) return error(request, "409 Conflict", "WebBusy");
    size_t received = 0;
    const uint32_t started = millis();
    while (received < request->content_len)
    {
        const int count = httpd_req_recv(request, reinterpret_cast<char *>(upload->buffer()), std::min<size_t>(4096, request->content_len - received));
        if (count <= 0 || millis() - started > 30000 || !upload->advance(count))
        {
            upload->abortReceive();
            return ESP_FAIL;
        }
        received += count;
    }
    if (!upload->submit())
    {
        upload->abortReceive();
        return error(request, "409 Conflict", "WebUploadCard");
    }
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"accepted\":true,\"id\":"); json.number(id); json.raw("}");
    httpd_resp_set_status(request, "202 Accepted");
    return sendJson(request, json);
}

esp_err_t WebService::cancelUpload(httpd_req_t *request)
{
    char text[16];
    uint32_t id;
    if (request->content_len || httpd_req_get_hdr_value_str(request, "X-Picardio-Upload", text, sizeof(text)) != ESP_OK || !WebProtocol::number(text, id))
        return error(request, "400 Bad Request", "WebInvalid");
    if (!m_sd.upload() || !m_sd.upload()->cancel(id)) return error(request, "409 Conflict", "WebChanged");
    httpd_resp_set_status(request, "202 Accepted");
    httpd_resp_set_type(request, "application/json; charset=utf-8");
    return httpd_resp_sendstr(request, "{\"accepted\":true}");
}

esp_err_t WebService::stations(httpd_req_t *request)
{
    uint32_t revision = 0;
    if (!m_stations.copyAll(m_stationScratch, revision)) return error(request, "409 Conflict", "WebChanged");
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"revision\":"); json.number(revision); json.raw(",\"entries\":[");
    bool comma = false;
    for (int i = 0; i < MAX_STATIONS; ++i)
    {
        const auto &value = m_stationScratch[i];
        if (comma) json.raw(",");
        comma = true;
        json.raw("{\"id\":"); json.number(i); json.raw(",\"name\":"); json.string(value.name);
        json.raw(",\"shortName\":"); json.string(value.shortName); json.raw(",\"url\":"); json.string(value.url);
        json.raw(",\"favorite\":"); json.raw(value.preset ? "true" : "false"); json.raw("}");
    }
    json.raw("]}");
    return sendJson(request, json);
}

esp_err_t WebService::editStation(httpd_req_t *request)
{
    char body[WebProtocol::STATION_EDIT_BODY_MAX + 1] = {};
    if (!request->content_len || request->content_len >= sizeof(body)) return error(request, "400 Bad Request", "WebStationInvalid");
    size_t used = 0;
    while (used < request->content_len)
    {
        const int received = httpd_req_recv(request, body + used, request->content_len - used);
        if (received <= 0) return ESP_FAIL;
        used += received;
    }
    uint32_t index = 0, revision = 0, id = 0;
    StationEdit value;
    if (!WebProtocol::stationEdit(body, used, index, revision, value)) return error(request, "400 Bad Request", "WebStationInvalid");
    using Result = StationService::EditResult;
    switch (m_stations.edit(index, revision, value, id))
    {
    case Result::Invalid: return error(request, "400 Bad Request", "WebStationInvalid");
    case Result::Changed: return error(request, "409 Conflict", "WebStationChanged");
    case Result::Busy: return error(request, "503 Service Unavailable", "WebBusy");
    case Result::Accepted: break;
    }
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"accepted\":true,\"id\":"); json.number(id); json.raw("}");
    httpd_resp_set_status(request, "202 Accepted");
    return sendJson(request, json);
}

esp_err_t WebService::replaceStations(httpd_req_t *request, bool reorder)
{
    if (!request->content_len || request->content_len > StationListTransfer::MAX_BODY) return error(request, "400 Bad Request", "WebListInvalid");
    size_t used = 0;
    while (used < request->content_len)
    {
        const int received = httpd_req_recv(request, m_json + used, request->content_len - used);
        if (received <= 0) return ESP_FAIL;
        used += received;
    }
    uint32_t revision = 0, id = 0;
    uint8_t order[MAX_STATIONS]{};
    const bool valid = reorder ? StationListTransfer::order(m_json, used, revision, order) : StationListTransfer::parse(m_json, used, revision, m_stationScratch);
    if (!valid) return error(request, "400 Bad Request", "WebListInvalid");
    using Result = StationService::EditResult;
    switch (m_stations.replace(revision, reorder ? nullptr : m_stationScratch, reorder ? order : nullptr, id))
    {
    case Result::Invalid: return error(request, "400 Bad Request", "WebListInvalid");
    case Result::Changed: return error(request, "409 Conflict", "WebStationChanged");
    case Result::Busy: return error(request, "503 Service Unavailable", "WebBusy");
    case Result::Accepted: break;
    }
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"accepted\":true,\"id\":"); json.number(id); json.raw("}");
    httpd_resp_set_status(request, "202 Accepted");
    return sendJson(request, json);
}

esp_err_t WebService::files(httpd_req_t *request)
{
    const auto before = m_sd.browser();
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"id\":"); json.number(before.requestId); json.raw(",\"media\":"); json.number(before.generation);
    json.raw(",\"state\":"); json.number(static_cast<unsigned>(before.state)); json.raw(",\"skipped\":"); json.number(before.skipped);
    json.raw(",\"path\":"); json.string(before.path); json.raw(",\"entries\":[");
    for (unsigned i = 0; i < before.count; ++i)
    {
        SdFileEntry entry;
        if (!m_sd.entry(before.requestId, i, entry)) return error(request, "409 Conflict", "WebChanged");
        if (i) json.raw(",");
        json.raw("{\"index\":"); json.number(i); json.raw(",\"name\":"); json.string(entry.name);
        json.raw(",\"directory\":"); json.raw(entry.directory ? "true" : "false"); json.raw("}");
    }
    json.raw("]}");
    const auto after = m_sd.browser();
    if (after.requestId != before.requestId || after.generation != before.generation || after.state != before.state) return error(request, "409 Conflict", "WebChanged");
    return sendJson(request, json);
}


esp_err_t WebService::scanWifi(httpd_req_t *request)
{
    if (request->method == HTTP_POST)
    {
        if (request->content_len) return error(request, "400 Bad Request", "WifiWebInvalid");
        if (!m_wifi.requestScan()) return error(request, "409 Conflict", "WifiScanBusy");
        httpd_resp_set_status(request, "202 Accepted");
        httpd_resp_set_type(request, "application/json; charset=utf-8");
        return httpd_resp_sendstr(request, "{\"accepted\":true}");
    }
    const auto scan = m_wifi.scanSnapshot();
    WebJson json(m_json, JSON_CAPACITY);
    json.raw("{\"state\":"); json.number(static_cast<unsigned>(scan.state));
    json.raw(",\"revision\":"); json.number(scan.revision);
    json.raw(",\"limited\":"); json.raw(scan.limited ? "true" : "false");
    json.raw(",\"networks\":[");
    for (unsigned i = 0; i < scan.count; ++i)
    {
        if (i) json.raw(",");
        json.raw("{\"ssid\":"); json.string(scan.networks[i].ssid);
        json.raw(",\"rssi\":"); json.number(scan.networks[i].rssi);
        json.raw(",\"open\":"); json.raw(scan.networks[i].open ? "true" : "false");
        json.raw("}");
    }
    json.raw("]}");
    return sendJson(request, json);
}

esp_err_t WebService::configureWifi(httpd_req_t *request)
{
    if (!request->content_len || request->content_len >= 256) return error(request, "400 Bad Request", "WifiWebInvalid");
    char body[256] = {};
    size_t used = 0;
    while (used < request->content_len)
    {
        const int received = httpd_req_recv(request, body + used, request->content_len - used);
        if (received <= 0) { wifiErase(body, sizeof(body)); return ESP_FAIL; }
        used += received;
    }
    WifiWebRequest pending;
    const bool valid = std::strlen(body) == used && pending.parse(body);
    wifiErase(body, sizeof(body));
    if (!valid) { wifiErase(&pending, sizeof(pending)); return error(request, "400 Bad Request", "WifiWebInvalid"); }
    const bool accepted = m_wifi.configure(pending);
    wifiErase(&pending, sizeof(pending));
    if (!accepted) return error(request, "409 Conflict", "WifiWebChanged");
    httpd_resp_set_status(request, "202 Accepted");
    httpd_resp_set_type(request, "application/json; charset=utf-8");
    return httpd_resp_sendstr(request, "{\"accepted\":true}");
}
