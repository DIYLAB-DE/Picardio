#ifndef PICARDIO_BRIGHTNESS_SERVICE_H
#define PICARDIO_BRIGHTNESS_SERVICE_H

#include <atomic>
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Bestätigte Displayhelligkeit ohne direkten Speicherzugriff. */
struct BrightnessSnapshot
{
    enum class State : uint8_t { Loading, Ready, Saving, Saved, Error };
    uint8_t percent = 47;
    State state = State::Loading;
    uint32_t revision = 0;
};

/** @brief Lädt und speichert Helligkeit ausschließlich im eigenen NVS-Worker. */
class BrightnessService
{
public:
    static constexpr uint8_t MIN_PERCENT = 5, MAX_PERCENT = 100, DEFAULT_PERCENT = 47;
    /** @brief Rechnet Prozent in PWM um. 47 Prozent ergeben PWM 120. */
    static constexpr uint8_t pwm(uint8_t percent) { return (static_cast<unsigned>(percent) * 255 + 50) / 100; }
    /** @brief Startet Laden und Speichern, ohne den Hauptablauf zu blockieren. */
    bool begin();
    /** @brief Übergibt genau einen gültigen Speicherauftrag, währenddessen bleibt der alte Wert aktiv. */
    bool request(uint32_t percent);
    /** @brief Kopiert den bestätigten Wert und Speicherzustand. */
    BrightnessSnapshot snapshot() const;
private:
    static void task(void *context);
    void run();
    QueueHandle_t m_requests = nullptr, m_status = nullptr;
    std::atomic<bool> m_busy{true};
};

#endif
