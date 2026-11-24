#ifndef PICARDIO_VOLUME_SERVICE_H
#define PICARDIO_VOLUME_SERVICE_H

#include <atomic>
#include <cstdint>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Lautstärke sofort im RAM, zusammengefasste NVS-Speicherung im eigenen Worker. */
class VolumeService
{
public:
    static constexpr uint8_t DEFAULT_VOLUME = 50;
    /** @brief Lädt den Startwert, ohne Hauptschleife oder Audiotask auf NVS warten zu lassen. */
    bool begin();
    /** @brief Meldet das abgeschlossene Laden, bei Speicherfehlern gilt die Werksvorgabe. */
    bool ready() const { return m_ready.load(); }
    /** @brief Liefert den aktuellen Bedienwert ohne Speicherzugriff. */
    uint8_t value() const { return m_value.load(); }
    /** @brief Ändert den Pegel begrenzt auf 0 bis 100 und reiht die Speicherung ein. Nur Hauptschleife. */
    bool adjust(int delta);

private:
    static void task(void *context);
    void run();
    QueueHandle_t m_requests = nullptr;
    std::atomic<uint8_t> m_value{DEFAULT_VOLUME};
    std::atomic<bool> m_ready{false};
};

#endif
