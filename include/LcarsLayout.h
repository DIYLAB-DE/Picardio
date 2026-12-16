#ifndef PICARDIO_LCARS_LAYOUT_H
#define PICARDIO_LCARS_LAYOUT_H

#include <cstdint>

/** @brief Gemeinsame Zeichen- und Touchgeometrie für 240 x 320 Pixel. */
namespace LcarsLayout
{
    struct Rect
    {
        int16_t x, y, w, h;
        bool contains(int xPos, int yPos) const { return xPos >= x && xPos < x + w && yPos >= y && yPos < y + h; }
    };
    constexpr Rect SCREEN{0, 0, 240, 320};
    constexpr int CONTENT_LEFT = 54;
    constexpr int CONTENT_RIGHT = SCREEN.w;
    constexpr int CONTENT_WIDTH = CONTENT_RIGHT - CONTENT_LEFT;
    constexpr int ELEMENT_RADIUS = 6;
    constexpr Rect FRAME_CORNER{0, 0, 72, 64};
    constexpr Rect FRAME_CUTOUT{44, 26, 28, 38};
    constexpr Rect FRAME_TOP[] = {{76, 0, 45, 26}, {125, 0, 70, 26}, {199, 0, 41, 26}};
    constexpr Rect HEADER{CONTENT_LEFT, 30, CONTENT_WIDTH, 34};
    constexpr Rect HEADER_VOLUME{192, 30, 48, 34};
    constexpr int HEADER_TITLE_Y = 52;
    constexpr int BUTTON_GAP = 6;
    constexpr Rect RAIL[] = {{0, 68, 44, 44}, {0, 116, 44, 44}, {0, 164, 44, 44}, {0, 212, 44, 44}};
    constexpr int NAV_ACTIVE_RADIUS = 15;
    constexpr Rect FOOT{0, 260, 44, 60};
    constexpr Rect STATUS_AREA{CONTENT_LEFT, 68, CONTENT_WIDTH, 20};
    constexpr Rect STATION{CONTENT_LEFT, 88, CONTENT_WIDTH, 42};
    constexpr Rect FAVORITE{206, 88, 34, 42};
    constexpr Rect METADATA{CONTENT_LEFT, 134, CONTENT_WIDTH, 40};
    constexpr Rect METERS{CONTENT_LEFT, 180, CONTENT_WIDTH, 26};
    constexpr Rect RADIO_LIST{CONTENT_LEFT, 212, 90, 50};
    constexpr Rect RADIO_FAVORITES{RADIO_LIST.x + RADIO_LIST.w + BUTTON_GAP, RADIO_LIST.y, RADIO_LIST.w, RADIO_LIST.h};
    constexpr Rect TRANSPORT[] = {
        {CONTENT_LEFT, 268, 52, 52},
        {CONTENT_LEFT + 52 + BUTTON_GAP, 268, CONTENT_WIDTH - 2 * 52 - 2 * BUTTON_GAP, 52},
        {CONTENT_RIGHT - 52, 268, 52, 52}
    };
    constexpr int SD_KEY_WIDTH = (TRANSPORT[1].w - BUTTON_GAP) / 2; ///< Breite von Zufall und Pause, beide teilen sich die Breite der Play-Taste darunter
    constexpr Rect SD_FILES{TRANSPORT[0].x, 212, TRANSPORT[0].w, 50}; ///< Die obere Reihe steht spaltengleich über den Wiedergabetasten
    constexpr Rect SD_SHUFFLE{TRANSPORT[1].x, SD_FILES.y, SD_KEY_WIDTH, SD_FILES.h};
    constexpr Rect SD_PAUSE{TRANSPORT[1].x + TRANSPORT[1].w - SD_KEY_WIDTH, SD_FILES.y, SD_KEY_WIDTH, SD_FILES.h};
    constexpr Rect SD_STOP{TRANSPORT[2].x, SD_FILES.y, TRANSPORT[2].w, SD_FILES.h};
    constexpr Rect TRANSPORT_AREA{CONTENT_LEFT, 268, CONTENT_WIDTH, 52};
    constexpr int LIST_ROWS = 3;
    constexpr Rect LIST_TOOLS{CONTENT_LEFT, 68, CONTENT_WIDTH, 44};
    constexpr Rect FILTER_ALL{CONTENT_LEFT, 68, 90, 44};
    constexpr Rect FILTER_FAVORITES{150, 68, 90, 44};
    constexpr Rect PARENT_FOLDER_TOUCH{CONTENT_LEFT, 68, 44, 44};
    constexpr Rect FOLDER_PATH{104, 68, 136, 44};
    constexpr Rect LIST_AREA{CONTENT_LEFT, 116, CONTENT_WIDTH, 140};
    constexpr Rect LIST_ROW[] = {{CONTENT_LEFT, 116, CONTENT_WIDTH, 44}, {CONTENT_LEFT, 164, CONTENT_WIDTH, 44}, {CONTENT_LEFT, 212, CONTENT_WIDTH, 44}};
    constexpr Rect FOLDER_OPEN[] = {{CONTENT_LEFT, 116, 138, 44}, {CONTENT_LEFT, 164, 138, 44}, {CONTENT_LEFT, 212, 138, 44}};
    constexpr Rect FOLDER_PLAY[] = {{196, 116, 44, 44}, {196, 164, 44, 44}, {196, 212, 44, 44}};
    constexpr Rect LIST_PAGER{CONTENT_LEFT, 268, CONTENT_WIDTH, 52};
    constexpr Rect PAGE_PREVIOUS{CONTENT_LEFT, 268, 44, 52};
    constexpr Rect PAGE_NEXT{196, 268, 44, 52};
    constexpr Rect PAGE_INFO{102, 268, 90, 52};
    constexpr Rect VOLUME_VALUE{CONTENT_LEFT, 68, CONTENT_WIDTH, 38};
    constexpr Rect QUIETER{CONTENT_LEFT, 112, (CONTENT_WIDTH - BUTTON_GAP) / 2, 46};
    constexpr Rect LOUDER{QUIETER.x + QUIETER.w + BUTTON_GAP, QUIETER.y, QUIETER.w, QUIETER.h};
    constexpr Rect LANGUAGE_DE{CONTENT_LEFT, QUIETER.y + QUIETER.h + BUTTON_GAP, QUIETER.w, 46};
    constexpr Rect LANGUAGE_EN{LOUDER.x, LANGUAGE_DE.y, LOUDER.w, LANGUAGE_DE.h};
    constexpr Rect NETWORK_STATUS{CONTENT_LEFT, LANGUAGE_DE.y + LANGUAGE_DE.h + BUTTON_GAP, CONTENT_WIDTH, 46};
    constexpr Rect WIFI_OPEN = NETWORK_STATUS;
    constexpr Rect WIFI_CONTENT{CONTENT_LEFT, 68, CONTENT_WIDTH, 196};
    constexpr int WIFI_MAC_LABEL_Y = 198;
    constexpr int WIFI_MAC_VALUE_Y = 212;
    constexpr Rect WIFI_TIMER{CONTENT_LEFT, 232, CONTENT_WIDTH, 32};
    constexpr Rect WIFI_ACTION{CONTENT_LEFT, 268, CONTENT_WIDTH, 52};
    constexpr Rect SD_INFO{CONTENT_LEFT, 88, CONTENT_WIDTH, 86};
    constexpr Rect SD_COVER{CONTENT_LEFT, 92, 64, 64};
    constexpr Rect SD_DETAILS{126, 88, 114, 86};
    constexpr Rect SD_PROGRESS{CONTENT_LEFT, 180, CONTENT_WIDTH, 26};
    constexpr Rect HOME_CLOCK{CONTENT_LEFT, 68, CONTENT_WIDTH, 94};
    constexpr Rect HOME_CLOCK_BANDS[] = {{CONTENT_LEFT, HOME_CLOCK.y, 52, 4},
                                        {CONTENT_LEFT + 52 + BUTTON_GAP, HOME_CLOCK.y, 70, 4},
                                        {CONTENT_RIGHT - 52, HOME_CLOCK.y, 52, 4}};
    constexpr Rect HOME_DATE{CONTENT_LEFT, HOME_CLOCK.y + HOME_CLOCK.h + BUTTON_GAP, CONTENT_WIDTH, 26};
    constexpr Rect HOME_TIME_STATUS{CONTENT_LEFT, HOME_DATE.y + HOME_DATE.h + BUTTON_GAP, CONTENT_WIDTH, 14};
    constexpr Rect HOME_SOURCE{CONTENT_LEFT, HOME_TIME_STATUS.y + HOME_TIME_STATUS.h + BUTTON_GAP,
                               CONTENT_WIDTH, SCREEN.h - HOME_TIME_STATUS.y - HOME_TIME_STATUS.h - BUTTON_GAP};
}

#endif
