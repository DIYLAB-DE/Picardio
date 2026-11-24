#ifndef PICARDIO_WEB_SCREENSHOT_H
#define PICARDIO_WEB_SCREENSHOT_H

#include <atomic>
#include <cstddef>
#include <cstdint>

/** @brief Ein HTTP-Auftrag besitzt eine eingefrorene, ausschließlich im Hauptablauf kopierte Ansicht. */
class WebScreenshot
{
public:
    static constexpr unsigned WIDTH = 240, HEIGHT = 320;
    static constexpr size_t FRAME_BYTES = WIDTH * HEIGHT * 2;
    static constexpr uint32_t TIMEOUT_MS = 1800;
    enum class State : uint8_t { Unavailable, Idle, Requested, Copying, Ready, Failed, Cancelled };
    /** @brief Gibt den einmaligen PSRAM-Puffer frei, nachdem die Dienste beendet wurden. */
    ~WebScreenshot();
    /** @brief Reserviert den Puffer einmalig, Fehler betrifft nur Bildschirmfotos. */
    bool begin();
    /** @brief Belegt den Puffer bis release, parallele Anfragen werden abgewiesen. */
    bool request(uint32_t now);
    /** @brief Prüft das Kopierzeitlimit auch beim Überlauf der Laufzeituhr. Nur HTTP-Besitzer. */
    bool timedOut(uint32_t now) const { return now - m_started >= TIMEOUT_MS; }
    /** @brief Kopiert nur einen ausdrücklich freigegebenen Framebuffer, null sperrt sensible Ansichten. */
    void poll(const void *frame);
    /** @brief Kopierzustand ohne Warten auf Zeichen- oder Netzwerkarbeit. */
    State state() const { return m_state.load(); }
    /** @brief Liefert das eigene eingefrorene RGB565BE-Bild ausschließlich nach erfolgreicher Kopie. */
    const uint8_t *data() const { return state() == State::Ready ? m_frame : nullptr; }
    /** @brief Beendet Übertragung oder Zeitlimit, eine laufende Kopie gibt ihren Platz selbst frei. */
    void release();
private:
    uint8_t *m_frame = nullptr;
    uint32_t m_started = 0;
    std::atomic<State> m_state{State::Unavailable};
};

#endif
