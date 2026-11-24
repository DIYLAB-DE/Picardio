#ifndef PICARDIO_SD_CONTROLLER_H
#define PICARDIO_SD_CONTROLLER_H

#include "SdService.h"
#include "RadioService.h"

/** @brief SD-Bedienweg für Touch, USB und Web. Ordnerauswahl und laufende Titelfolge bleiben getrennt. */
class SdController
{
public:
    enum class Action : uint8_t { PlayPause, Stop, Previous, Next, Pause };
    enum class FolderState : uint8_t { None, Loading, Empty, Subfolders, Error, Limited };
    enum class RepeatMode : uint8_t { Off, One, All };
    /** @brief Verknüpft Browser und einzigen Audio-Besitzer. Alle Aufrufe erfolgen in der Hauptschleife. */
    SdController(SdService &sd, RadioService &audio) : m_sd(sd), m_audio(audio) {}
    /** @brief Reserviert die unabhängige Titelfolge einmalig im PSRAM. */
    bool begin();
    /** @brief Meldet den verfügbaren einmaligen Titelfolgenpuffer. */
    bool ready() const { return m_tracks != nullptr; }
    /** @brief Gibt ausschließlich den eigenen RAM-Puffer frei. */
    ~SdController();
    SdController(const SdController &) = delete;
    SdController &operator=(const SdController &) = delete;
    /** @brief Übernimmt Ordneraufträge, entwertet alte Karten und setzt gewählte Ordnerfolgen am Titelende fort. */
    void update();
    /** @brief Öffnet den zuletzt betrachteten Ordner, ohne die Wiedergabe zu ändern. */
    bool openBrowser();
    /** @brief Fordert einen Kartenordner ohne Dateizugriff an. */
    bool navigate(const char *path);
    /** @brief Fordert den Elternordner an, die Kartenwurzel wird nicht verlassen. */
    bool parent();
    /** @brief Öffnet einen Ordner oder übernimmt die Dateien seines bestätigten Ergebnisses und startet die Auswahl. */
    bool select(uint32_t requestId, size_t index);
    /** @brief Liest nur die direkten Audiodateien eines bestätigten Ordners und startet dessen Titelfolge. */
    bool playFolder(uint32_t requestId, size_t index);
    /** @brief Rückmeldung zur angeforderten Ordnerfolge, unabhängig von der bisherigen Audioquelle. */
    FolderState folderState() const { return m_folderState; }
    /** @brief Pause, Stopp und Titelsprung gehen ausschließlich an den gemeinsamen Audioworker. */
    bool request(Action action);
    /** @brief PLAY schaltet während der Wiedergabe kurz die Titelwiederholung, gehalten ab 800 ms die ganze Folge. */
    bool playGesture(bool held);
    /** @brief Ändert ausschließlich den Wiederholmodus, ohne Wiedergabe oder Ordnerauftrag auszulösen. */
    bool setRepeatMode(RepeatMode mode);
    /** @brief Gemeinsamer flüchtiger Wiederholmodus für Geräte- und Webbedienung. */
    RepeatMode repeatMode() const { return m_repeatMode; }
    /** @brief Gewählter Titel, ohne Aussage über erfolgreiche Wiedergabe. */
    const SdFileEntry *selected() const { return m_current < m_count ? &m_tracks[m_current] : nullptr; }
    /** @brief Zahl der Dateien in der übernommenen Ordnerfolge. */
    size_t count() const { return m_count; }
    /** @brief Nullbasierte Auswahl innerhalb der Ordnerfolge. */
    size_t current() const { return m_current; }
    /** @brief Angeforderter Browserordner, unabhängig vom gewählten Titel. */
    const char *browsePath() const { return m_path; }

private:
    bool play();
    void cancelFolder();
    SdService &m_sd;
    RadioService &m_audio;
    SdFileEntry *m_tracks = nullptr;
    size_t m_count = 0, m_current = 0;
    uint32_t m_mediaGeneration = 0, m_seenGeneration = 0;
    uint32_t m_folderRequest = 0, m_folderAudioGeneration = 0, m_playGeneration = 0;
    FolderState m_folderState = FolderState::None;
    RepeatMode m_repeatMode = RepeatMode::Off;
    bool m_folderSequence = false, m_wasFile = false;
    bool m_waiting = false, m_browserOpened = false;
    char m_path[256] = "/";
};

#endif
