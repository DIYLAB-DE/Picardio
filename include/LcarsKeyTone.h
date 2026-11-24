#ifndef PICARDIO_LCARS_KEY_TONE_H
#define PICARDIO_LCARS_KEY_TONE_H

#include <AudioOutputMixer.h>
#include <atomic>

/** @brief Kurzer LCARS-Doppelton mit weichen Flanken, zeitlich unabhängig von der Musikabtastrate. */
class LcarsKeyTone : public AudioOutputEffect
{
public:
    /** @brief Verknüpft den atomaren Bedienauftrag. Der Auftraggeber greift nie auf PCM zu. */
    explicit LcarsKeyTone(std::atomic<bool> &requested) : m_requested(requested) {}
    /** @brief Meldet einen laufenden Ton oder einen ausstehenden Tippauftrag. */
    bool active() const override { return m_position < DURATION || m_requested.load(); }
    /** @brief Addiert denselben Ton getrennt auf beide Stereokanäle mit begrenzter Summe. */
    void render(int32_t *samples, size_t frames, uint32_t rate, float leftGain, float rightGain) override;
    /** @brief Schreibt die Zeit nur für angenommene I2S-Frames fort. */
    void advance(size_t frames, uint32_t rate) override;

private:
    static constexpr uint64_t DURATION = uint64_t{64} << 32; // Millisekunden in Q32
    std::atomic<bool> &m_requested;
    uint64_t m_position = DURATION;
};

#endif
