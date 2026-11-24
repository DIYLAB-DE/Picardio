#ifndef PICARDIO_HOME_SCREEN_H
#define PICARDIO_HOME_SCREEN_H

#include "LcarsCanvas.h"
#include "ClockTime.h"
#include "I18n.h"

/** @brief Fertige Quelleninformationen aus den bestätigten Audio- und Auswahlzuständen. */
struct HomeSource
{
    bool file = false;
    UiText status = UiText::SelectedSource;
    char name[160] = {};
    char detail[160] = {};
};

/** @brief Hauptscreen mit kopierter Ortszeit und reiner Ansichts-Navigation, ohne Audiozugriff. */
class HomeScreen
{
public:
    enum class Navigation : uint8_t { None, Radio, Sd };
    /** @brief Verwendet den vorhandenen PSRAM-Zeichenpuffer. */
    explicit HomeScreen(LcarsCanvas &canvas) : m_canvas(canvas) {}
    /** @brief Zeichnet den Hauptscreen vollständig nach einem Ansichtswechsel. */
    void show(const TimeSnapshot &time, const HomeSource &source, Language language);
    /** @brief Aktualisiert nur geänderte Uhr-, Datums-, Status- oder Quellenbereiche. */
    void refresh(const TimeSnapshot &time, const HomeSource &source, Language language);
    /** @brief Liefert das Ziel der Quellenkarte, die Hauptnavigation gehört dem gemeinsamen Ansichtsbesitzer. */
    Navigation tap(int x, int y) const;

private:
    void draw();
    void clock();
    void date();
    void timeStatus();
    void source();
    const char *label(UiText key) const { return I18n::text(key, m_language); }
    LcarsCanvas &m_canvas;
    TimeSnapshot m_time;
    HomeSource m_source;
    Language m_language = Language::German;
};

#endif
