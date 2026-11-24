#include "HomeScreen.h"

#include "LcarsTheme.h"
#include "Project.h"
#include <cstdio>
#include <cstring>

namespace
{
    using namespace LcarsLayout;
    using namespace LcarsTheme;
    using Font = UiAssets::Font;
    using Datum = lgfx::textdatum_t;
}

void HomeScreen::show(const TimeSnapshot &time, const HomeSource &source, Language language)
{
    m_time = time;
    m_source = source;
    m_language = language;
    draw();
}

void HomeScreen::draw()
{
    m_canvas.frame();
    m_canvas.text(label(UiText::TitleHome), Font::Heading, HEADER.x, HEADER_TITLE_Y, PEACH, Datum::middle_left);
    m_canvas.text(Picardio::TAGLINE, Font::Small, CONTENT_RIGHT, HEADER_TITLE_Y, LILAC, Datum::middle_right);
    m_canvas.mainNavigation(LcarsCanvas::Section::Home, m_language);
    clock();
    date();
    timeStatus();
    source();
    m_canvas.flush(SCREEN);
}

void HomeScreen::clock()
{
    m_canvas.surface().fillRect(HOME_CLOCK.x, HOME_CLOCK.y, HOME_CLOCK.w, HOME_CLOCK.h, BACKGROUND);
    constexpr uint32_t colors[] = {APRICOT, LILAC, BLUE};
    for (unsigned i = 0; i < 3; ++i)
    {
        const auto &band = HOME_CLOCK_BANDS[i];
        m_canvas.surface().fillSmoothRoundRect(band.x, band.y, band.w, band.h, band.h / 2, colors[i]);
    }
    char text[8] = "--:--";
    if (m_time.valid) std::snprintf(text, sizeof(text), "%02u:%02u", m_time.hour, m_time.minute);
    m_canvas.text(text, Font::Clock, HOME_CLOCK.x + HOME_CLOCK.w / 2, HOME_CLOCK.y + HOME_CLOCK.h / 2 + 3, APRICOT, Datum::middle_center);
}

void HomeScreen::date()
{
    m_canvas.surface().fillRect(HOME_DATE.x, HOME_DATE.y, HOME_DATE.w, HOME_DATE.h, BACKGROUND);
    if (!m_time.valid) return;
    constexpr UiText weekdays[] = {UiText::Sunday, UiText::Monday, UiText::Tuesday, UiText::Wednesday, UiText::Thursday, UiText::Friday, UiText::Saturday};
    constexpr UiText months[] = {UiText::January, UiText::February, UiText::March, UiText::April, UiText::May, UiText::June,
                               UiText::July, UiText::August, UiText::September, UiText::October, UiText::November, UiText::December};
    if (m_time.weekday > 6 || m_time.month < 1 || m_time.month > 12) return;
    char text[80];
    std::snprintf(text, sizeof(text), label(UiText::HomeDateFormat), label(weekdays[m_time.weekday]),
                  static_cast<unsigned>(m_time.day), label(months[m_time.month - 1]), static_cast<unsigned>(m_time.year));
    m_canvas.text(text, Font::Heading, HOME_DATE.x + HOME_DATE.w / 2, HOME_DATE.y + HOME_DATE.h / 2, BLUE, Datum::middle_center);
}

void HomeScreen::timeStatus()
{
    m_canvas.surface().fillRect(HOME_TIME_STATUS.x, HOME_TIME_STATUS.y, HOME_TIME_STATUS.w, HOME_TIME_STATUS.h, BACKGROUND);
    UiText text = UiText::TimeSynchronizing;
    switch (m_time.state)
    {
    case TimeSnapshot::State::WaitingWifi: text = UiText::RadioWaitingWifi; break;
    case TimeSnapshot::State::Ready: text = UiText::TimeBerlin; break;
    case TimeSnapshot::State::Offline: text = UiText::TimeOffline; break;
    case TimeSnapshot::State::Unavailable: text = UiText::TimeUnavailable; break;
    case TimeSnapshot::State::Synchronizing: break;
    }
    m_canvas.text(label(text), Font::Small, HOME_TIME_STATUS.x + HOME_TIME_STATUS.w / 2, HOME_TIME_STATUS.y, DIM, Datum::top_center);
}

void HomeScreen::source()
{
    m_canvas.surface().fillRect(HOME_SOURCE.x, HOME_SOURCE.y, HOME_SOURCE.w, HOME_SOURCE.h, BACKGROUND);
    m_canvas.surface().fillSmoothRoundRect(HOME_SOURCE.x, HOME_SOURCE.y, HOME_SOURCE.w, HOME_SOURCE.h, ELEMENT_RADIUS, BUTTON);
    m_canvas.surface().fillSmoothRoundRect(HOME_SOURCE.x + HOME_SOURCE.w - 24, HOME_SOURCE.y + 8, 16, 4, 2, m_source.file ? ORANGE : LILAC);
    char fitted[160];
    m_canvas.fit(label(m_source.status), fitted, Font::Small, HOME_SOURCE.w - 40);
    m_canvas.text(fitted, Font::Small, HOME_SOURCE.x + 8, HOME_SOURCE.y + 8, LILAC);
    m_canvas.fit(m_source.name, fitted, Font::Heading, HOME_SOURCE.w - 16);
    m_canvas.text(fitted, Font::Heading, HOME_SOURCE.x + 8, HOME_SOURCE.y + 38, PEACH, Datum::middle_left);
    m_canvas.fit(m_source.detail, fitted, Font::Small, HOME_SOURCE.w - 16);
    m_canvas.text(fitted, Font::Small, HOME_SOURCE.x + 8, HOME_SOURCE.y + 60, DIM);
    m_canvas.text(label(m_source.file ? UiText::OpenPlayer : UiText::OpenRadio), Font::Label, HOME_SOURCE.x + 8, HOME_SOURCE.y + HOME_SOURCE.h - 23, PEACH);
}

void HomeScreen::refresh(const TimeSnapshot &time, const HomeSource &source, Language language)
{
    if (language != m_language) { show(time, source, language); return; }
    const bool clockChanged = time.valid != m_time.valid || time.hour != m_time.hour || time.minute != m_time.minute;
    const bool dateChanged = time.valid != m_time.valid || time.year != m_time.year || time.month != m_time.month || time.day != m_time.day;
    const bool statusChanged = time.state != m_time.state;
    const bool sourceChanged = source.file != m_source.file || source.status != m_source.status ||
                               strcmp(source.name, m_source.name) || strcmp(source.detail, m_source.detail);
    m_time = time;
    m_source = source;
    if (clockChanged) { clock(); m_canvas.flush(HOME_CLOCK); }
    if (dateChanged) { date(); m_canvas.flush(HOME_DATE); }
    if (statusChanged) { timeStatus(); m_canvas.flush(HOME_TIME_STATUS); }
    if (sourceChanged) { this->source(); m_canvas.flush(HOME_SOURCE); }
}

HomeScreen::Navigation HomeScreen::tap(int x, int y) const
{
    if (HOME_SOURCE.contains(x, y)) return m_source.file ? Navigation::Sd : Navigation::Radio;
    return Navigation::None;
}
