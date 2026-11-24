#include "RtcPcf85063.h"
#include "ClockTime.h"

namespace
{
    constexpr uint8_t ADDRESS = 0x51;
    constexpr uint8_t UTC_MARKER = 0xA7; ///< Picardio: UTC, Jahre 2000 bis 2099
    constexpr uint8_t CONTROL_RUN = 0x01; ///< 24-Stunden-Modus, 12,5 pF Quarzlast
    constexpr uint8_t MONTH_DAYS[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    int decimal(uint8_t bcd)
    {
        if ((bcd & 15) > 9 || (bcd >> 4) > 9) return -1;
        return (bcd >> 4) * 10 + (bcd & 15);
    }

    uint8_t bcd(int value) { return static_cast<uint8_t>((value / 10) * 16 + value % 10); }

    bool decode(const uint8_t (&data)[11], time_t &utc, bool requireMarker)
    {
        // STOP, Testbetrieb, Softreset und 12-Stunden-Modus werden nicht als laufende UTC-Uhr akzeptiert.
        if ((data[0] & 0xB2) || (data[4] & 0x80) || (requireMarker && data[3] != UTC_MARKER)) return false;
        const int second = decimal(data[4] & 0x7F), minute = decimal(data[5] & 0x7F);
        const int hour = decimal(data[6] & 0x3F), day = decimal(data[7] & 0x3F);
        const int weekday = data[8] & 7, month = decimal(data[9] & 0x1F), year = decimal(data[10]);
        if (second < 0 || second > 59 || minute < 0 || minute > 59 || hour < 0 || hour > 23 ||
            month < 1 || month > 12 || year < 24 || year > 99 || weekday > 6 || day < 1 ||
            day > MONTH_DAYS[month - 1] + (month == 2 && year % 4 == 0)) return false;
        int days = 10957; // Tage zwischen 1970 und 2000, keine lokale Zeitzone bei der RTC-Konvertierung.
        for (int y = 0; y < year; ++y) days += 365 + (y % 4 == 0);
        for (int m = 1; m < month; ++m) days += MONTH_DAYS[m - 1] + (m == 2 && year % 4 == 0);
        days += day - 1;
        if ((days + 4) % 7 != weekday) return false;
        utc = static_cast<time_t>(days) * 86400 + hour * 3600 + minute * 60 + second;
        return ClockTime::plausible(utc);
    }
}

RtcPcf85063::State RtcPcf85063::read(time_t &utc)
{
    utc = 0;
    uint8_t data[11]{};
    if (!m_bus.read(ADDRESS, 0, data, sizeof(data))) return State::Unavailable;
    return decode(data, utc, true) ? State::Ready : State::Invalid;
}

bool RtcPcf85063::readCalendar(time_t &utc, bool requireMarker)
{
    uint8_t data[11]{};
    return m_bus.read(ADDRESS, 0, data, sizeof(data)) && decode(data, utc, requireMarker);
}

bool RtcPcf85063::set(time_t utc)
{
    if (!ClockTime::plausible(utc)) return false;
    tm calendar{};
    if (!gmtime_r(&utc, &calendar)) return false;
    const uint8_t data[] = {bcd(calendar.tm_sec), bcd(calendar.tm_min), bcd(calendar.tm_hour),
                           bcd(calendar.tm_mday), static_cast<uint8_t>(calendar.tm_wday),
                           bcd(calendar.tm_mon + 1), bcd(calendar.tm_year - 100)};
    // Ein unterbrochener Schreibvorgang darf beim nächsten Start nie eine halbe Kalenderzeit freigeben.
    if (!m_bus.writeByte(ADDRESS, 0x03, 0)) return false;
    const bool stopped = m_bus.writeByte(ADDRESS, 0x00, CONTROL_RUN | 0x20);
    const bool written = stopped && m_bus.writeByte(ADDRESS, 0x01, 0x07) && // CLKOUT und Interrupts aus
                         m_bus.writeByte(ADDRESS, 0x11, 0) && // Timer aus
                         m_bus.write(ADDRESS, 0x04, data, sizeof(data));
    // Auch nach einem Fehler wird versucht, den Zähler wieder laufen zu lassen. Die Kennung bleibt ungültig.
    const bool running = m_bus.writeByte(ADDRESS, 0x00, CONTROL_RUN);
    time_t checked = 0;
    if (!written || !running || !readCalendar(checked, false) || checked < utc || checked > utc + 1) return false;
    if (!m_bus.writeByte(ADDRESS, 0x03, UTC_MARKER)) return false;
    return readCalendar(checked, true) && checked >= utc && checked <= utc + 1;
}
