#ifndef PICARDIO_CLOCK_TIME_H
#define PICARDIO_CLOCK_TIME_H

#include <cstdint>
#include <ctime>

/** @brief Kopierter Zeitstand mit getrennter RTC-Herkunft und tatsächlicher NTP-Bestätigung. */
struct TimeSnapshot
{
    enum class State : uint8_t { WaitingWifi, Synchronizing, Ready, Offline, Unavailable };
    enum class Source : uint8_t { None, Rtc, Ntp };
    State state = State::WaitingWifi;
    Source source = Source::None;
    bool valid = false;
    time_t unixSeconds = 0, lastSync = 0;
    uint16_t year = 0;
    uint8_t month = 0, day = 0, weekday = 0, hour = 0, minute = 0, second = 0;
};

/** @brief Systemzeit und lokale Kalenderdaten, unabhängig von der UI-Sprache. */
namespace ClockTime
{
    // POSIX-Regel für Europe/Berlin, Umstellung am letzten Sonntag im März und Oktober.
    constexpr char BERLIN_TZ[] = "CET-1CEST,M3.5.0,M10.5.0/3";
    /** @brief Akzeptiert Zeitstempel von 2024 bis einschließlich 2099. */
    bool plausible(time_t value);
    /** @brief Wandelt bestätigte NTP- oder RTC-Systemzeit um, lastSync bleibt ausschließlich NTP. */
    TimeSnapshot sample(time_t now, time_t confirmed, bool connected, time_t rtcConfirmed = 0);
}

#endif
