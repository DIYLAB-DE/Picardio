#ifndef PICARDIO_AUDIO_PEAKS_H
#define PICARDIO_AUDIO_PEAKS_H

#include <cstdint>

/** @brief Spitzen aus dem 32-Bit-Stereo-PCM vor Lautstärke/Klangregelung, ohne Gleitkomma oder Allokation. */
namespace AudioPeaks
{
    struct Block { uint32_t packed = 0; bool signal = false; };
    /** @brief Erfasst beide Kanäle, auch INT32_MIN ist ohne vorzeichenbehafteten Überlauf erlaubt. */
    inline Block capture(const int32_t *samples, int frames)
    {
        uint32_t left = 0, right = 0;
        if (!samples || frames <= 0) return {};
        for (int i = 0; i < frames; ++i)
        {
            const int32_t l = samples[2 * i], r = samples[2 * i + 1];
            const uint32_t ml = l < 0 ? 0u - static_cast<uint32_t>(l) : static_cast<uint32_t>(l);
            const uint32_t mr = r < 0 ? 0u - static_cast<uint32_t>(r) : static_cast<uint32_t>(r);
            if (ml > left) left = ml;
            if (mr > right) right = mr;
        }
        return {(left >> 16) | (right & 0xFFFF0000u), left != 0 || right != 0};
    }
    /** @brief Behält die Spitzen beider Kanäle über mehrere PCM-Blöcke unabhängig voneinander. */
    inline uint32_t merge(uint32_t previous, uint32_t block)
    {
        const uint32_t left = (previous & 0xFFFF) > (block & 0xFFFF) ? previous & 0xFFFF : block & 0xFFFF;
        const uint32_t right = (previous >> 16) > (block >> 16) ? previous & 0xFFFF0000u : block & 0xFFFF0000u;
        return left | right;
    }
}

#endif
