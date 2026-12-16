#include "RadioScreen.h"

#include "LcarsTheme.h"
#include "Project.h"
#include "StringUtils.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    using Font = UiAssets::Font;
    using Icon = UiAssets::Icon;
    using Datum = lgfx::textdatum_t;

    // Programmpegel in zwölf Stufen von -48 bis -4 dBFS, ohne Berechnung im Audiotask.
    uint8_t segments(uint16_t peak)
    {
        constexpr uint16_t thresholds[] = {131, 207, 328, 519, 823, 1305, 2068, 3277, 5194, 8231, 13045, 20675};
        uint8_t count = 0;
        while (count < 12 && peak >= thresholds[count]) ++count;
        return count;
    }
}

bool RadioScreen::begin(bool touchReady)
{
    m_touchReady = touchReady;
    if (!m_canvas.begin()) return false;
    m_sdScreen.begin();
    draw();
    return true;
}

bool RadioScreen::active() const
{
    using State = RadioSnapshot::State;
    return m_radio.source == RadioSnapshot::Source::Radio && (m_radio.state == State::Changing || m_radio.state == State::WaitingWifi ||
           m_radio.state == State::Connecting || m_radio.state == State::Buffering || m_radio.state == State::Playing);
}

UiText RadioScreen::stateText() const
{
    if (!m_touchReady) return UiText::TouchUnavailable;
    if (m_radio.source == RadioSnapshot::Source::Greeting) return UiText::Greeting;
    if (m_radio.source == RadioSnapshot::Source::File)
        return m_radio.state == RadioSnapshot::State::Playing || m_radio.state == RadioSnapshot::State::Paused || m_radio.state == RadioSnapshot::State::Buffering || m_radio.state == RadioSnapshot::State::Connecting ? UiText::SdActive : UiText::RadioReady;
    switch (m_radio.state)
    {
    case RadioSnapshot::State::Starting:
    case RadioSnapshot::State::Changing: return UiText::RadioUpdating;
    case RadioSnapshot::State::Paused:
    case RadioSnapshot::State::Finished:
    case RadioSnapshot::State::Stopped: return UiText::RadioReady;
    case RadioSnapshot::State::WaitingWifi: return UiText::RadioWaitingWifi;
    case RadioSnapshot::State::Connecting: return UiText::RadioConnecting;
    case RadioSnapshot::State::Buffering: return UiText::RadioBuffering;
    case RadioSnapshot::State::Playing: return UiText::RadioPlaying;
    case RadioSnapshot::State::Error: return UiText::RadioError;
    case RadioSnapshot::State::Unavailable: return UiText::ServiceError;
    }
    return UiText::ServiceError;
}

UiText RadioScreen::feedback() const
{
    if (m_stationStatus.state == StationSnapshot::State::Unavailable) return UiText::ServiceError;
    if (m_stationStatus.state == StationSnapshot::State::Loading) return UiText::StationsLoading;
    if (m_stationStatus.save == StationSnapshot::Save::Saving) return UiText::FavoriteSaving;
    if (m_saveVisible)
        return m_stationStatus.save == StationSnapshot::Save::Error ? UiText::FavoriteError : UiText::FavoriteSaved;
    return UiText::Count;
}

void RadioScreen::button(const Rect &rect, Icon icon, uint32_t background, uint32_t color)
{
    m_canvas.button(rect, icon, background, color);
}

void RadioScreen::draw()
{
    if (m_view == View::Home) { m_homeScreen.show(m_time, homeSource(), m_language); return; }
    if (m_view == View::Sd) { m_sdScreen.show(m_radio, m_language); return; }
    m_canvas.frame();
    drawHeader();
    drawRail();
    if (m_view == View::Radio)
    {
        drawStatus();
        drawStation();
        drawMetadata();
        drawMeters();
        drawBrowse();
        drawTransport();
    }
    else if (m_view == View::Stations)
    {
        drawListTools();
        drawList();
        drawLive();
    }
    else if (m_view == View::Wifi) drawWifi();
    else
    {
        drawControls();
        drawTransport();
    }
    m_canvas.flush(SCREEN);
}

void RadioScreen::drawHeader()
{
    m_canvas.surface().fillRect(HEADER.x, HEADER.y, HEADER.w, HEADER.h, BACKGROUND);
    const UiText heading = m_view == View::Stations ? (m_controller.favoritesOnly() ? UiText::TitleFavorites : UiText::TitleStations) :
                           m_view == View::Wifi ? UiText::Wifi : m_view == View::Controls ? UiText::TitleControls : UiText::TitleRadio;
    m_canvas.text(label(heading), Font::Heading, HEADER.x,
                  (m_view == View::Radio || m_view == View::Controls) ? HEADER_TITLE_Y : 44, PEACH, Datum::middle_left);
    if (m_view != View::Stations && m_view != View::Wifi)
    {
        m_canvas.icon(Icon::Volume, HEADER_VOLUME.x + 1, 33, m_radio.volume ? BLUE : DIM, BACKGROUND);
        char level[8];
        std::snprintf(level, sizeof(level), "%u", m_radio.volume);
        m_canvas.text(level, Font::Small, CONTENT_RIGHT, 45, BLUE, Datum::middle_right);
    }
}

void RadioScreen::drawRail()
{
    m_canvas.mainNavigation((m_view == View::Controls || m_view == View::Wifi) ? LcarsCanvas::Section::Controls : LcarsCanvas::Section::Radio, m_language);
}

void RadioScreen::drawListTools()
{
    const Rect rects[] = {FILTER_ALL, FILTER_FAVORITES};
    for (unsigned i = 0; i < 2; ++i)
    {
        const bool selected = m_controller.favoritesOnly() == static_cast<bool>(i);
        const auto &rect = rects[i];
        m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, selected ? LILAC : BUTTON);
        m_canvas.text(label(i ? UiText::RailFavorites : UiText::RailAll), Font::Label,
                      rect.x + rect.w / 2, rect.y + rect.h / 2, selected ? BACKGROUND : TEXT, Datum::middle_center);
    }
}

void RadioScreen::drawStatus()
{
    m_canvas.surface().fillRect(STATUS_AREA.x, STATUS_AREA.y, STATUS_AREA.w, STATUS_AREA.h, BACKGROUND);
    const UiText message = feedback();
    if (message != UiText::Count)
    {
        char fitted[160];
        m_canvas.fit(label(message), fitted, Font::Small, STATUS_AREA.w);
        m_canvas.text(fitted, Font::Small, STATUS_AREA.x, 71, LILAC);
        return;
    }
    char count[20];
    std::snprintf(count, sizeof(count), "%02d / %02u", m_controller.selected() + 1, m_stationStatus.count);
    m_canvas.text(count, Font::Small, STATUS_AREA.x, 71, BLUE);
    char fitted[160];
    m_canvas.fit(label(stateText()), fitted, Font::Small, STATUS_AREA.w - 55);
    m_canvas.text(fitted, Font::Small, CONTENT_RIGHT, 71, m_radio.state == RadioSnapshot::State::Playing ? PEACH : DIM, Datum::top_right);
}

void RadioScreen::drawStation()
{
    m_canvas.surface().fillRect(STATION.x, STATION.y, STATION.w, STATION.h, BACKGROUND);
    Station station;
    const bool ready = m_stations.getStation(m_controller.selected(), station);
    const char *name = ready ? station.shortName : Picardio::NAME;
    const int nameWidth = FAVORITE.x - STATION.x - 4;
    const Font font = m_canvas.width(name, Font::Station) <= nameWidth ? Font::Station : Font::Heading;
    char fitted[160];
    m_canvas.fit(name, fitted, font, nameWidth);
    m_canvas.text(fitted, font, STATION.x, 107, PEACH, Datum::middle_left);
    m_canvas.icon(ready && station.preset ? Icon::Star : Icon::StarOutline, FAVORITE.x + 8, 96, ready && station.preset ? ORANGE : DIM, BACKGROUND);
}

void RadioScreen::drawMetadata()
{
    m_canvas.surface().fillRect(METADATA.x, METADATA.y, METADATA.w, METADATA.h, BACKGROUND);
    const bool playing = m_radio.source == RadioSnapshot::Source::Radio && (m_radio.state == RadioSnapshot::State::Playing || m_radio.state == RadioSnapshot::State::Buffering);
    const char *value = playing ? (m_radio.title[0] ? m_radio.title : label(UiText::NoMetadata)) :
                        m_radio.state == RadioSnapshot::State::Error ? label(UiText::RetryPlayback) : Picardio::TAGLINE;
    char clean[160], first[160], second[160];
    stringutils::safeCopyUtf8(clean, value);
    for (char *p = clean; *p; ++p) if (static_cast<uint8_t>(*p) < 32) *p = ' ';
    m_canvas.wrap(clean, first, second, Font::Body, METADATA.w);
    m_canvas.text(first, Font::Body, METADATA.x, METADATA.y, playing ? TEXT : DIM);
    m_canvas.text(second, Font::Body, METADATA.x, METADATA.y + 20, DIM);
}

void RadioScreen::drawMeters()
{
    m_canvas.surface().fillRect(METERS.x, METERS.y, METERS.w, METERS.h, BACKGROUND);
    for (int channel = 0; channel < 2; ++channel)
    {
        const int y = METERS.y + channel * 13;
        m_canvas.text(label(channel ? UiText::MeterRight : UiText::MeterLeft), Font::Small, METERS.x, y - 3, LILAC);
        for (int segment = 0; segment < 12; ++segment)
        {
            const int start = METERS.x + 14 + segment * (METERS.w - 14) / 12;
            const int end = METERS.x + 14 + (segment + 1) * (METERS.w - 14) / 12;
            m_canvas.surface().fillSmoothRoundRect(start, y + 1, end - start - 3, 7, 1,
                                                   segment < m_levels[channel] ? (segment < 8 ? BLUE : ORANGE) : INACTIVE);
        }
    }
}

void RadioScreen::drawBrowse()
{
    const Rect rects[] = {RADIO_LIST, RADIO_FAVORITES};
    for (unsigned i = 0; i < 2; ++i)
    {
        const auto &rect = rects[i];
        m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, LILAC);
        m_canvas.icon(i ? Icon::StarOutline : Icon::List, rect.x + 8, rect.y + (rect.h - UiAssets::ICON_SIZE) / 2, BACKGROUND, LILAC);
        m_canvas.text(label(i ? UiText::RailFavorites : UiText::RailList), Font::Label,
                      rect.x + (rect.w + 26) / 2, rect.y + rect.h / 2, BACKGROUND, Datum::middle_center);
    }
}

void RadioScreen::drawTransport()
{
    if (m_view == View::Controls && m_controlsFromSd) { m_sdScreen.transport(m_radio); return; }
    const auto &transport = TRANSPORT;
    button(transport[0], Icon::Previous, BUTTON, TEXT);
    button(transport[1], active() ? Icon::Stop : Icon::Play, APRICOT, BACKGROUND);
    button(transport[2], Icon::Next, BUTTON, TEXT);
}

void RadioScreen::drawList()
{
    int indices[MAX_STATIONS];
    const unsigned count = m_stations.list(m_controller.favoritesOnly(), indices);
    const unsigned pages = std::max(1u, (count + LIST_ROWS - 1) / LIST_ROWS);
    if (m_page >= pages) m_page = pages - 1;
    m_canvas.surface().fillRect(LIST_AREA.x, LIST_AREA.y, LIST_AREA.w, LIST_AREA.h, BACKGROUND);
    for (int row = 0; row < LIST_ROWS && m_page * LIST_ROWS + row < static_cast<int>(count); ++row)
    {
        const auto &rect = LIST_ROW[row];
        const int index = indices[m_page * LIST_ROWS + row];
        Station station;
        if (!m_stations.getStation(index, station)) continue;
        const bool playing = m_radio.state == RadioSnapshot::State::Playing && m_radio.playingStationIndex == index;
        const bool selected = m_controller.selected() == index;
        const uint32_t background = playing ? LILAC : BUTTON;
        const uint32_t foreground = playing ? BACKGROUND : PEACH;
        m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, background);
        m_canvas.surface().fillRect(rect.x, rect.y, 24, rect.h, selected ? ORANGE : BLUE);
        char number[8];
        std::snprintf(number, sizeof(number), "%02d", index + 1);
        m_canvas.text(number, Font::Label, rect.x + 20, rect.y + rect.h - 5, BACKGROUND, Datum::bottom_right);
        char fitted[160];
        const int textWidth = rect.w - 64;
        const Font font = m_canvas.width(station.shortName, Font::Heading) <= textWidth ? Font::Heading : Font::Label;
        m_canvas.fit(station.shortName, fitted, font, textWidth);
        m_canvas.text(fitted, font, rect.x + 30, rect.y + 14, foreground, Datum::middle_left);
        const UiText detail = playing ? UiText::RadioPlaying : selected ? UiText::SelectedStation : station.preset ? UiText::FavoriteSingular : UiText::Count;
        m_canvas.fit(label(detail), fitted, Font::Small, textWidth);
        m_canvas.text(fitted, Font::Small, rect.x + 30, rect.y + 27, playing ? BACKGROUND : DIM);
        m_canvas.icon(station.preset ? Icon::Star : Icon::StarOutline, rect.x + rect.w - 28, rect.y + 10, playing ? BACKGROUND : ORANGE, background);
    }
    if (!count)
    {
        const UiText message = m_stationStatus.state == StationSnapshot::State::Loading ? UiText::StationsLoading :
                               m_stationStatus.state == StationSnapshot::State::Unavailable ? UiText::ServiceError :
                               m_controller.favoritesOnly() ? UiText::NoFavorites : UiText::NoStations;
        char first[160], second[160];
        m_canvas.wrap(label(message), first, second, Font::Body, LIST_AREA.w);
        m_canvas.text(first, Font::Body, CONTENT_LEFT, 142, TEXT);
        m_canvas.text(second, Font::Body, CONTENT_LEFT, 162, DIM);
    }
}

void RadioScreen::drawLive()
{
    UiText status = feedback();
    if (status == UiText::Count) status = m_radio.source == RadioSnapshot::Source::Radio && m_radio.state == RadioSnapshot::State::Playing ? UiText::KeepsPlaying : stateText();
    int indices[MAX_STATIONS];
    const unsigned count = m_stations.list(m_controller.favoritesOnly(), indices);
    const unsigned pages = std::max(1u, (count + LIST_ROWS - 1) / LIST_ROWS);
    m_canvas.pager(m_page, pages, label(status));
}

void RadioScreen::drawVolume()
{
    m_canvas.surface().fillRect(VOLUME_VALUE.x, VOLUME_VALUE.y, VOLUME_VALUE.w, VOLUME_VALUE.h, BACKGROUND);
    m_canvas.text(label(UiText::Volume), Font::Body, CONTENT_LEFT, 85, PEACH, Datum::middle_left);
    char volume[12];
    std::snprintf(volume, sizeof(volume), "%u", m_radio.volume);
    m_canvas.text(volume, Font::Station, CONTENT_RIGHT, 85, BLUE, Datum::middle_right);
}

void RadioScreen::drawControls()
{
    drawVolume();
    button(QUIETER, Icon::Minus, BUTTON, TEXT);
    button(LOUDER, Icon::Plus, BUTTON, TEXT);
    const Rect languages[] = {LANGUAGE_DE, LANGUAGE_EN};
    for (int i = 0; i < 2; ++i)
    {
        const auto &rect = languages[i];
        const bool selected = (m_language == Language::English) == (i == 1);
        const auto background = selected ? APRICOT : BUTTON;
        m_canvas.surface().fillSmoothRoundRect(rect.x, rect.y, rect.w, rect.h, ELEMENT_RADIUS, background);
        m_canvas.text(label(i ? UiText::English : UiText::German), Font::Label, rect.x + rect.w / 2, rect.y + rect.h / 2,
                      selected ? BACKGROUND : TEXT, Datum::middle_center);
    }
    drawNetwork();
}

void RadioScreen::drawNetwork()
{
    m_canvas.surface().fillSmoothRoundRect(NETWORK_STATUS.x, NETWORK_STATUS.y, NETWORK_STATUS.w, NETWORK_STATUS.h, ELEMENT_RADIUS, BUTTON);
    m_canvas.text(label(UiText::WifiSetupTitle), Font::Label, NETWORK_STATUS.x + 8, NETWORK_STATUS.y + 5, PEACH);
    char text[80], fitted[160];
    if (m_languageState == LanguageSnapshot::State::Saving || m_languageState == LanguageSnapshot::State::Error)
        stringutils::safeCopyUtf8(text, label(m_languageState == LanguageSnapshot::State::Saving ? UiText::FavoriteSaving : UiText::FavoriteError));
    else if (m_network.state == WifiSnapshot::State::Connected && m_network.ip[0])
        std::snprintf(text, sizeof(text), "%s: %s", label(UiText::IpAddress), m_network.ip);
    else stringutils::safeCopyUtf8(text, label(m_network.state == WifiSnapshot::State::Connecting ? UiText::Connecting : UiText::Disconnected));
    const Font font = m_canvas.width(text, Font::Body) <= NETWORK_STATUS.w - 16 ? Font::Body : Font::Small;
    m_canvas.fit(text, fitted, font, NETWORK_STATUS.w - 16);
    m_canvas.text(fitted, font, NETWORK_STATUS.x + 8, NETWORK_STATUS.y + 24, TEXT);
}

void RadioScreen::setNetwork(const WifiSnapshot &network)
{
    const bool macChanged = std::strcmp(network.stationMac, m_network.stationMac) != 0;
    const bool changed = macChanged || network.state != m_network.state || std::strcmp(network.ip, m_network.ip) || network.setupActive != m_network.setupActive ||
                         network.setupError != m_network.setupError || network.setupSeconds != m_network.setupSeconds || network.result != m_network.result;
    const bool onlyTime = !macChanged && network.state == m_network.state && !std::strcmp(network.ip, m_network.ip) && network.setupActive && m_network.setupActive &&
                          network.setupError == m_network.setupError && network.result == m_network.result;
    m_network = network;
    if (!m_autoSetupShown && network.setupActive && !network.saved)
    {
        m_autoSetupShown = true;
        m_view = View::Wifi;
        draw();
        return;
    }
    if (!changed) return;
    if (m_view == View::Controls) { drawNetwork(); m_canvas.flush(NETWORK_STATUS); }
    else if (m_view == View::Wifi)
    {
        if (onlyTime) { drawWifiTimer(); m_canvas.flush(WIFI_TIMER); }
        else { drawWifi(); m_canvas.flush(WIFI_CONTENT); m_canvas.flush(WIFI_ACTION); }
    }
}

void RadioScreen::openList()
{
    m_page = 0;
    int indices[MAX_STATIONS];
    const size_t count = m_stations.list(m_controller.favoritesOnly(), indices);
    for (size_t i = 0; i < count; ++i) if (indices[i] == m_controller.selected()) m_page = i / LIST_ROWS;
    m_view = View::Stations;
    draw();
}

void RadioScreen::page(int direction)
{
    int indices[MAX_STATIONS];
    const int count = m_stations.list(m_controller.favoritesOnly(), indices);
    const int pages = std::max(1, (count + LIST_ROWS - 1) / LIST_ROWS);
    m_page = (m_page + pages + direction) % pages;
    drawList();
    drawLive();
    m_canvas.flush(LIST_AREA);
    m_canvas.flush(LIST_PAGER);
}

void RadioScreen::pending()
{
    const auto volume = m_radio.volume;
    m_radio = RadioSnapshot{};
    m_radio.volume = volume;
    m_radio.state = RadioSnapshot::State::Changing;
    m_levels[0] = m_levels[1] = 0;
}

void RadioScreen::command(RadioController::Action action)
{
    if (!m_controller.request(action)) return;
    using Action = RadioController::Action;
    if (action == Action::Play || action == Action::Stop || action == Action::Previous || action == Action::Next)
    {
        RadioSnapshot next;
        next.volume = m_radio.volume;
        next.state = RadioSnapshot::State::Changing;
        refresh(next, m_stations.snapshot(), m_now);
    }
}

bool RadioScreen::activate(const TouchPoint &point)
{
    const auto hit = [&](const Rect &rect) { return rect.contains(point.x, point.y); };
    if (m_view == View::Wifi)
    {
        if (!hit(WIFI_ACTION) || m_network.result == WifiSnapshot::Result::Testing) return false;
        m_wifiRequest = m_network.setupActive ? -1 : 1;
        return true;
    }
    if (m_view == View::Home)
    {
        const auto target = m_homeScreen.tap(point.x, point.y);
        if (target == HomeScreen::Navigation::None) return false;
        m_view = target == HomeScreen::Navigation::Sd ? View::Sd : View::Radio;
        draw();
        return true;
    }
    if (m_view == View::Stations)
    {
        if (hit(FILTER_ALL) || hit(FILTER_FAVORITES))
        {
            m_controller.setFavoritesOnly(hit(FILTER_FAVORITES));
            m_page = 0;
            draw();
        }
        else if (hit(PAGE_PREVIOUS)) page(-1);
        else if (hit(PAGE_NEXT)) page(1);
        else
        {
            int indices[MAX_STATIONS];
            const size_t count = m_stations.list(m_controller.favoritesOnly(), indices);
            for (int row = 0; row < LIST_ROWS && m_page * LIST_ROWS + row < static_cast<int>(count); ++row)
            {
                if (!hit(LIST_ROW[row])) continue;
                const int index = indices[m_page * LIST_ROWS + row];
                if (point.x >= FAVORITE.x)
                {
                    Station station;
                    if (m_stations.getStation(index, station)) m_controller.setFavorite(index, !station.preset);
                }
                else if (m_controller.select(index))
                {
                    pending();
                    m_view = View::Radio;
                    draw();
                }
                return true;
            }
            return false;
        }
        return true;
    }
    if (hit(HEADER_VOLUME))
    {
        m_controlsFromSd = m_radio.source == RadioSnapshot::Source::File;
        m_view = View::Controls;
        draw();
        return true;
    }
    using Action = RadioController::Action;
    const auto &transport = TRANSPORT;
    if (m_view == View::Controls && m_controlsFromSd && (hit(transport[0]) || hit(transport[1]) || hit(transport[2])))
    {
        m_sdPlayer.request(hit(transport[0]) ? SdController::Action::Previous : hit(transport[2]) ? SdController::Action::Next : SdController::Action::PlayPause);
        return true;
    }
    if (hit(transport[0])) command(Action::Previous);
    else if (hit(transport[1])) command(active() ? Action::Stop : Action::Play);
    else if (hit(transport[2])) command(Action::Next);
    else if (m_view == View::Radio)
    {
        if (hit(FAVORITE)) command(Action::ToggleFavorite);
        else if (hit(RADIO_LIST) || hit(RADIO_FAVORITES))
        {
            m_controller.setFavoritesOnly(hit(RADIO_FAVORITES));
            openList();
        }
        else if (hit(STATION)) openList();
        else return false;
    }
    else if (m_view == View::Controls)
    {
        if (hit(WIFI_OPEN)) { m_view = View::Wifi; draw(); }
        else if (hit(QUIETER)) command(Action::Quieter);
        else if (hit(LOUDER)) command(Action::Louder);
        else if (hit(LANGUAGE_DE) || hit(LANGUAGE_EN))
        {
            m_languageService.request(hit(LANGUAGE_EN) ? Language::English : Language::German);
        }
        else return false;
    }
    return true;
}

bool RadioScreen::navigate(const TouchPoint &point)
{
    // Die linke Randzone gehört zur festen Navigation, nie zu einer Listenaktion.
    if (point.x >= RAIL[0].x + RAIL[0].w) return false;
    for (unsigned i = 0; i < 4; ++i)
    {
        if (point.y < RAIL[i].y || point.y >= RAIL[i].y + RAIL[i].h) continue;
        constexpr View views[] = {View::Home, View::Radio, View::Sd, View::Controls};
        if (i == 3) m_controlsFromSd = m_radio.source == RadioSnapshot::Source::File;
        // RADIO und SD öffnen auch aus ihren Listen wieder den jeweiligen Player.
        if (m_view != views[i] || m_view == View::Sd)
        {
            m_view = views[i];
            draw();
        }
        return true;
    }
    return false;
}

bool RadioScreen::update(const TouchPoint &point, uint32_t now)
{
    m_now = now;
    const auto event = m_gesture.update(point, now);
    if (event.kind == TouchGesture::Kind::Tap && navigate(event.origin)) return true;
    if (m_view == View::Sd)
    {
        const auto navigation = m_sdScreen.touch(event);
        if (navigation == SdPlayerScreen::Navigation::Controls) { m_controlsFromSd = m_radio.source == RadioSnapshot::Source::File; m_view = View::Controls; draw(); }
        return navigation != SdPlayerScreen::Navigation::None;
    }
    if (event.kind == TouchGesture::Kind::Tap) return activate(event.origin);
    else if (event.kind != TouchGesture::Kind::None && event.origin.x >= CONTENT_LEFT)
    {
        if (m_view == View::Stations) page(event.kind == TouchGesture::Kind::Up ? 1 : -1);
        else if (m_view == View::Radio && event.origin.y >= 68 && event.origin.y < 212) openList();
    }
    return false;
}

void RadioScreen::refresh(const RadioSnapshot &radio, const StationSnapshot &stations, uint32_t now)
{
    const auto language = m_languageService.snapshot();
    const bool languageChanged = language.language != m_language;
    const bool languageStateChanged = language.state != m_languageState;
    m_language = language.language;
    m_languageState = language.state;
    const bool sdLoading = m_sdPlayer.folderState() == SdController::FolderState::Loading;
    const bool sdChanged = sdLoading != m_sdLoading;
    m_sdLoading = sdLoading;
    const bool sourceChanged = radio.source != m_radio.source;
    const bool stateChanged = sourceChanged || radio.state != m_radio.state || radio.generation != m_radio.generation || radio.stationIndex != m_radio.stationIndex;
    // Ein externer Quellenwechsel aktualisiert auch den Transportkontext der bereits offenen Einstellungen.
    if (sourceChanged && m_view == View::Controls) m_controlsFromSd = radio.source == RadioSnapshot::Source::File;
    const bool volumeChanged = radio.volume != m_radio.volume;
    const bool titleChanged = strcmp(radio.title, m_radio.title) != 0;
    const bool stationChanged = stations.revision != m_stationStatus.revision || stations.state != m_stationStatus.state || m_controller.selected() != m_selected;
    const bool filterChanged = m_controller.favoritesOnly() != m_filter;
    const bool wasFeedback = m_saveVisible;
    if (stations.revision != m_stationStatus.revision && (stations.save == StationSnapshot::Save::Saved || stations.save == StationSnapshot::Save::Error))
    {
        m_saveVisible = true;
        m_saveUntil = now + (stations.save == StationSnapshot::Save::Error ? 5000 : 2000);
    }
    if (m_saveVisible && static_cast<int32_t>(now - m_saveUntil) >= 0) m_saveVisible = false;
    const bool feedbackChanged = wasFeedback != m_saveVisible || stations.save != m_stationStatus.save;
    bool metersChanged = false;
    const uint16_t peaks[] = {radio.peakLeft, radio.peakRight};
    for (int i = 0; i < 2; ++i)
    {
        const uint8_t next = radio.source == RadioSnapshot::Source::Radio && radio.state == RadioSnapshot::State::Playing && radio.volume ?
                             std::max<uint8_t>(segments(peaks[i]), m_levels[i] ? m_levels[i] - 1 : 0) : 0;
        metersChanged |= next != m_levels[i];
        m_levels[i] = next;
    }
    m_radio = radio;
    m_stationStatus = stations;
    m_selected = m_controller.selected();
    m_filter = m_controller.favoritesOnly();
    if (m_view == View::Sd) { m_sdScreen.refresh(radio, m_language); return; }
    if (languageChanged) { draw(); return; }
    if (m_view == View::Wifi) return;
    if (languageStateChanged && m_view == View::Controls) { drawNetwork(); m_canvas.flush(NETWORK_STATUS); }
    if (m_view == View::Home) { m_homeScreen.refresh(m_time, homeSource(), m_language); return; }
    if (filterChanged && m_view == View::Stations) { m_page = 0; draw(); return; }
    if (volumeChanged) { drawHeader(); m_canvas.flush(HEADER); }
    if (m_view == View::Radio)
    {
        if (stateChanged || stationChanged || feedbackChanged) { drawStatus(); m_canvas.flush(STATUS_AREA); }
        if (stationChanged)
        {
            drawStation();
            m_canvas.flush(STATION);
        }
        if (stateChanged || titleChanged) { drawMetadata(); m_canvas.flush(METADATA); }
        if (stateChanged || metersChanged) { drawMeters(); m_canvas.flush(METERS); }
        if (stateChanged) { drawTransport(); m_canvas.flush(TRANSPORT_AREA); }
    }
    else if (m_view == View::Stations)
    {
        if (stateChanged || stationChanged)
        {
            drawList(); m_canvas.flush(LIST_AREA);
        }
        if (stateChanged || stationChanged || feedbackChanged) { drawLive(); m_canvas.flush(LIST_PAGER); }
    }
    else
    {
        if (volumeChanged) { drawVolume(); m_canvas.flush(VOLUME_VALUE); }
        if (stateChanged || (m_controlsFromSd && sdChanged)) { drawTransport(); m_canvas.flush(TRANSPORT_AREA); }
    }
}

HomeSource RadioScreen::homeSource() const
{
    HomeSource result;
    result.file = m_radio.source == RadioSnapshot::Source::File;
    using State = RadioSnapshot::State;
    if (m_radio.source == RadioSnapshot::Source::Greeting)
    {
        result.status = m_radio.state == State::Playing ? UiText::NowPlaying : UiText::FileLoading;
        stringutils::safeCopyUtf8(result.name, label(UiText::Greeting));
        return result;
    }
    switch (m_radio.state)
    {
    case State::Playing: result.status = UiText::NowPlaying; break;
    case State::Paused: result.status = UiText::Pause; break;
    case State::Changing: result.status = UiText::RadioUpdating; break;
    case State::WaitingWifi: result.status = UiText::RadioWaitingWifi; break;
    case State::Connecting: result.status = result.file ? UiText::FileLoading : UiText::RadioConnecting; break;
    case State::Buffering: result.status = UiText::RadioBuffering; break;
    case State::Error: result.status = result.file ? UiText::FileError : UiText::RadioError; break;
    case State::Unavailable: result.status = UiText::ServiceError; break;
    default: break;
    }
    if (result.file)
    {
        const auto *selected = m_sdPlayer.selected();
        const char *path = m_radio.filePath[0] ? m_radio.filePath : selected ? selected->path : "";
        const char *leaf = strrchr(path, '/');
        stringutils::safeCopyUtf8(result.name, m_radio.title[0] ? m_radio.title : leaf ? leaf + 1 : label(UiText::SdPlayer));
        stringutils::safeCopyUtf8(result.detail, m_radio.artist[0] ? m_radio.artist : label(UiText::SdPlayer));
    }
    else
    {
        Station station;
        const char *name = m_radio.stationName[0] ? m_radio.stationName :
                           m_stations.getStation(m_controller.selected(), station) ? station.shortName : label(UiText::Radio);
        stringutils::safeCopyUtf8(result.name, name);
        stringutils::safeCopyUtf8(result.detail, m_radio.title[0] ? m_radio.title : label(UiText::Radio));
    }
    for (char *text : {result.name, result.detail})
        for (char *p = text; *p; ++p) if (static_cast<uint8_t>(*p) < 32) *p = ' ';
    return result;
}


void RadioScreen::drawWifi()
{
    m_canvas.surface().fillRect(WIFI_CONTENT.x, WIFI_CONTENT.y, WIFI_CONTENT.w, WIFI_CONTENT.h, BACKGROUND);
    if (m_network.setupActive)
    {
        m_canvas.text(label(UiText::WifiSetupNetwork), Font::Small, CONTENT_LEFT, 68, DIM);
        m_canvas.text(m_network.setupSsid, Font::Body, CONTENT_LEFT, 84, TEXT);
        m_canvas.text(label(UiText::WifiSetupKey), Font::Small, CONTENT_LEFT, 108, DIM);
        m_canvas.text(m_network.setupPassword, Font::Station, CONTENT_LEFT, 124, APRICOT);
        m_canvas.text(label(UiText::WifiSetupAddress), Font::Small, CONTENT_LEFT, 162, DIM);
        char address[40];
        std::snprintf(address, sizeof(address), "http://%s", m_network.setupIp);
        m_canvas.text(address, Font::Body, CONTENT_LEFT, 178, BLUE);
        drawWifiTimer();
    }
    else
    {
        char first[160], second[160];
        m_canvas.wrap(label(UiText::WifiSetupTitle), first, second, Font::Body, WIFI_CONTENT.w);
        m_canvas.text(first, Font::Body, CONTENT_LEFT, 76, PEACH);
        m_canvas.text(second, Font::Body, CONTENT_LEFT, 98, PEACH);
        m_canvas.text(label(UiText::WifiSetupRadioWarning), Font::Small, CONTENT_LEFT, 136, TEXT);
        m_canvas.text(label(UiText::WifiSetupSdHint), Font::Small, CONTENT_LEFT, 154, TEXT);
        m_canvas.text(label(UiText::WifiSetupMinutes), Font::Small, CONTENT_LEFT, 176, BLUE);
        m_canvas.text(label(m_network.setupError ? UiText::WifiSetupFailed : UiText::WifiSetupHint), Font::Small, CONTENT_LEFT, 234, DIM);
    }
    m_canvas.text(label(UiText::WifiMac), Font::Small, CONTENT_LEFT, WIFI_MAC_LABEL_Y, DIM);
    m_canvas.text(m_network.stationMac[0] ? m_network.stationMac : label(UiText::WifiMacUnavailable),
                  Font::Body, CONTENT_LEFT, WIFI_MAC_VALUE_Y, TEXT);
    const bool disabled = m_network.result == WifiSnapshot::Result::Testing;
    // WIFI_ACTION liegt außerhalb von WIFI_CONTENT. Ohne Löschen mischten die AA-Ecken beim Wechsel zwischen Dunkel und Apricot mit der vorigen Tastenfarbe.
    m_canvas.surface().fillRect(WIFI_ACTION.x, WIFI_ACTION.y, WIFI_ACTION.w, WIFI_ACTION.h, BACKGROUND);
    m_canvas.surface().fillSmoothRoundRect(WIFI_ACTION.x, WIFI_ACTION.y, WIFI_ACTION.w, WIFI_ACTION.h, ELEMENT_RADIUS, disabled ? BUTTON : APRICOT);
    m_canvas.text(label(m_network.setupActive ? UiText::WifiSetupStop : UiText::WifiSetupStart), Font::Label,
                  WIFI_ACTION.x + WIFI_ACTION.w / 2, WIFI_ACTION.y + WIFI_ACTION.h / 2, disabled ? DIM : BACKGROUND, Datum::middle_center);
}


void RadioScreen::drawWifiTimer()
{
    m_canvas.surface().fillRect(WIFI_TIMER.x, WIFI_TIMER.y, WIFI_TIMER.w, WIFI_TIMER.h, BACKGROUND);
    char remaining[32];
    std::snprintf(remaining, sizeof(remaining), "%u:%02u", m_network.setupSeconds / 60, m_network.setupSeconds % 60);
    m_canvas.text(remaining, Font::Label, CONTENT_LEFT, 237, PEACH);
    if (m_network.result == WifiSnapshot::Result::Saved) m_canvas.text(label(UiText::WebSaved), Font::Small, CONTENT_RIGHT, 241, BLUE, Datum::top_right);
}
