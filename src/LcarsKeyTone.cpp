#include "LcarsKeyTone.h"
#include <algorithm>
#include <climits>

namespace
{
    // Eine kleine Sinustabelle ersetzt trigonometrische Aufrufe im Ausgabetask.
    constexpr int16_t sine[] = {
        0,3212,6393,9512,12539,15446,18204,20787,23170,25329,27245,28898,30273,31356,32137,32609,
        32767,32609,32137,31356,30273,28898,27245,25329,23170,20787,18204,15446,12539,9512,6393,3212,
        0,-3212,-6393,-9512,-12539,-15446,-18204,-20787,-23170,-25329,-27245,-28898,-30273,-31356,-32137,-32609,
        -32767,-32609,-32137,-31356,-30273,-28898,-27245,-25329,-23170,-20787,-18204,-15446,-12539,-9512,-6393,-3212
    };
    int32_t oscillator(uint64_t time, unsigned frequency)
    {
        const uint32_t phase = static_cast<uint32_t>(time * frequency / 1000);
        const unsigned index = phase >> 26;
        const uint32_t fraction = (phase >> 10) & 65535;
        return sine[index] + (static_cast<int64_t>(sine[(index + 1) % 64] - sine[index]) * fraction / 65536);
    }
    int32_t sample(uint64_t time)
    {
        const bool second = time >= (uint64_t{39} << 32);
        const uint64_t local = second ? time - (uint64_t{39} << 32) : time;
        const uint64_t length = uint64_t{second ? 25u : 34u} << 32;
        if (local >= length) return 0;
        const uint64_t ramp = uint64_t{4} << 32;
        const uint64_t envelope = std::min({local, length - local, ramp});
        const int32_t wave = oscillator(local, second ? 2600 : 1850);
        // Spitzenpegel etwa -15 dBFS vor der gemeinsamen Lautstärke.
        return static_cast<int64_t>(wave) * 11600 * static_cast<int64_t>(envelope) / static_cast<int64_t>(ramp);
    }
    int32_t mix(int32_t music, int32_t tone, float gain)
    {
        const int64_t effect = static_cast<int64_t>(tone * std::clamp(gain, 0.0f, 1.0f));
        return static_cast<int32_t>(std::clamp(static_cast<int64_t>(music) + effect,
                                             static_cast<int64_t>(INT32_MIN), static_cast<int64_t>(INT32_MAX)));
    }
}

void LcarsKeyTone::render(int32_t *samples, size_t frames, uint32_t rate, float leftGain, float rightGain)
{
    // Schnelle Mehrfachtipps verlängern keinen laufenden Ton und erzeugen keinen Rückstau.
    if (m_requested.exchange(false) && m_position >= DURATION) m_position = 0;
    if (!rate) return;
    const uint64_t step = (uint64_t{1000} << 32) / rate;
    for (size_t frame = 0; frame < frames; ++frame)
    {
        const uint64_t time = m_position + frame * step;
        if (time >= DURATION) break;
        const int32_t tone = sample(time);
        samples[2 * frame] = mix(samples[2 * frame], tone, leftGain);
        samples[2 * frame + 1] = mix(samples[2 * frame + 1], tone, rightGain);
    }
}

void LcarsKeyTone::advance(size_t frames, uint32_t rate)
{
    if (rate) m_position = std::min(DURATION, m_position + frames * ((uint64_t{1000} << 32) / rate));
}
