#ifndef PICARDIO_UI_CAPTURE_H
#define PICARDIO_UI_CAPTURE_H

#include <cstddef>
#include <cstdint>

/** @brief USB-Bilddiagnose mit eingefrorener PSRAM-Kopie und begrenzten Ausgabeblöcken. */
class UiCapture
{
public:
    static constexpr size_t FRAME_BYTES = 240 * 320 * 2;
    /** @brief Gibt den ausschließlich für Diagnose verwendeten Puffer frei. */
    ~UiCapture();
    /** @brief Reserviert den Diagnosepuffer einmalig. Ausfall beeinträchtigt die UI nicht. */
    bool begin();
    /** @brief Friert das sichtbare RGB565-Bild aus der Hauptschleife ein. Keine neue Allokation. */
    bool request(const void *frame);
    /** @brief Sendet höchstens vier Hexblöcke, nur bei Platz im USB-Sendepuffer. */
    void poll();
private:
    uint8_t *m_frame = nullptr;
    size_t m_offset = 0;
    uint32_t m_lastProgress = 0;
    bool m_active = false;
    bool m_header = false;
};

#endif
