#ifndef PICARDIO_LANGUAGE_SERVICE_H
#define PICARDIO_LANGUAGE_SERVICE_H

#include "I18n.h"
#include <atomic>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

/** @brief Gemeinsame Sprache und Ergebnis des letzten Speicherzugriffs. */
struct LanguageSnapshot
{
    enum class State : uint8_t { Loading, Ready, Saving, Saved, Error };
    Language language = Language::German;
    State state = State::Loading;
};

/** @brief NVS-Zugriff im eigenen Worker, Touch und Browser übergeben nur Anforderungen. */
class LanguageService
{
public:
    /** @brief Startet Laden und Speichern der gemeinsamen Sprache. */
    bool begin();
    /** @brief Reiht eine Sprachwahl ein, parallele Änderungen werden abgewiesen. */
    bool request(Language language);
    /** @brief Kopiert Sprache und Speicherzustand ohne Wartezeit. */
    LanguageSnapshot snapshot() const;

private:
    static void task(void *context);
    void run();
    QueueHandle_t m_requests = nullptr, m_status = nullptr;
    std::atomic<bool> m_busy{true};
};

#endif
