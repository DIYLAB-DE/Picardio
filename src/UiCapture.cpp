#include "UiCapture.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <cstdlib>
#include <cstdio>
#include <cstring>

UiCapture::~UiCapture() { free(m_frame); }

bool UiCapture::begin()
{
    if (!m_frame) m_frame = static_cast<uint8_t *>(heap_caps_malloc(FRAME_BYTES, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    return m_frame != nullptr;
}

bool UiCapture::request(const void *frame)
{
    if (!m_frame || !frame || m_active) return false;
    memcpy(m_frame, frame, FRAME_BYTES);
    m_offset = 0;
    m_lastProgress = millis();
    m_active = m_header = true;
    return true;
}

void UiCapture::poll()
{
    if (!m_active) return;
    if (millis() - m_lastProgress >= 5000)
    {
        m_active = false;
        Serial.println("UI IMAGE ABORT");
        return;
    }
    // HWCDC kann die Verbindung kurz als inaktiv melden. Die Kopie bleibt bis zum Zeitlimit erhalten.
    if (!Serial || Serial.availableForWrite() < 160) return;
    if (m_header)
    {
        Serial.println("UI IMAGE BEGIN 240 320 RGB565BE");
        m_header = false;
    }
    constexpr char HEX_DIGITS[] = "0123456789abcdef";
    for (int block = 0; block < 4 && m_offset < FRAME_BYTES && Serial.availableForWrite() >= 160; ++block)
    {
        char line[160];
        size_t length = std::snprintf(line, sizeof(line), "UI PIX %06lu ", static_cast<unsigned long>(m_offset));
        for (size_t i = 0; i < 64; ++i)
        {
            const auto byte = m_frame[m_offset + i];
            line[length++] = HEX_DIGITS[byte >> 4];
            line[length++] = HEX_DIGITS[byte & 15];
        }
        line[length++] = '\n';
        if (Serial.write(reinterpret_cast<const uint8_t *>(line), length) != length)
        {
            m_active = false;
            Serial.println("UI IMAGE ABORT");
            return;
        }
        m_offset += 64;
        m_lastProgress = millis();
    }
    if (m_offset == FRAME_BYTES && Serial.availableForWrite() >= 32)
    {
        Serial.println("UI IMAGE END");
        m_active = false;
    }
}
