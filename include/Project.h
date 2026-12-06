#ifndef PICARDIO_PROJECT_H
#define PICARDIO_PROJECT_H

#include <cstdint>

namespace Picardio
{
    constexpr char NAME[] = "Picardio";              ///< Projekt- und Gerätename
    constexpr char BUILD_LABEL[] = "v26.12.06-v2-test.1"; ///< Kennung des noch nicht am V2-Gerät bestätigten Teststands
    constexpr char TAGLINE[] = "Make it play.";      ///< Leitspruch in beiden UI-Sprachen
    constexpr uint16_t DISPLAY_WIDTH = 240;          ///< Logische Breite im Hochformat
    constexpr uint16_t DISPLAY_HEIGHT = 320;         ///< Logische Höhe im Hochformat
    constexpr uint8_t DISPLAY_ROTATION = 2;          ///< Startlage und Rückfall ohne eindeutige Sensordaten
    constexpr uint8_t IMU_VERTICAL_AXIS = 0;         ///< X aus Einbauzeichnung abgeleitet und am Gerät bestätigt
    constexpr bool IMU_ROTATION_ZERO_POSITIVE = false; ///< X zum USB-Anschluss, siehe docs/Geräte-und-Anschlüsse.md
    static_assert(DISPLAY_ROTATION == 0 || DISPLAY_ROTATION == 2, "Picardio benötigt Hochformat");
    static_assert(IMU_VERTICAL_AXIS <= 1, "Die senkrechte Bildachse muss X oder Y sein");
}

#endif
