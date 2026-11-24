#include "ClockTime.h"

bool ClockTime::plausible(time_t value)
{
    return value >= 1704067200LL && value < 4102444800LL;
}

TimeSnapshot ClockTime::sample(time_t now, time_t confirmed, bool connected, time_t rtcConfirmed)
{
    TimeSnapshot result;
    result.state = connected ? TimeSnapshot::State::Synchronizing : TimeSnapshot::State::WaitingWifi;
    const bool ntp = plausible(confirmed);
    if ((!ntp && !plausible(rtcConfirmed)) || !plausible(now)) return result;
    tm local{};
    if (!localtime_r(&now, &local)) return result;
    result.valid = true;
    result.source = ntp ? TimeSnapshot::Source::Ntp : TimeSnapshot::Source::Rtc;
    result.state = connected ? TimeSnapshot::State::Ready : TimeSnapshot::State::Offline;
    result.unixSeconds = now;
    result.lastSync = ntp ? confirmed : 0;
    result.year = local.tm_year + 1900;
    result.month = local.tm_mon + 1;
    result.day = local.tm_mday;
    result.weekday = local.tm_wday;
    result.hour = local.tm_hour;
    result.minute = local.tm_min;
    result.second = local.tm_sec;
    return result;
}
