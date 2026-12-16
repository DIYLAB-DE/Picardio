#ifndef PICARDIO_SD_CONTROLLER_H
#define PICARDIO_SD_CONTROLLER_H

#include "SdService.h"
#include "RadioService.h"

/** @brief SD-Bedienweg für Touch, USB und Web. Ordnerauswahl und laufende Titelfolge bleiben getrennt. */
class SdController
{
public:
    enum class Action : uint8_t { PlayPause, Stop, Previous, Next, Pause };
    enum class FolderState : uint8_t { None, Loading, Empty, Subfolders, Error, Limited, NoTracks };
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
    /** @brief Rückmeldung zur angeforderten Ordnerfolge oder Zufallssuche, unabhängig von der bisherigen Audioquelle. NoTracks meldet eine Zufallssuche ohne Titel. */
    FolderState folderState() const { return m_folderState; }
    /** @brief Pause, Stopp und Titelsprung gehen ausschließlich an den gemeinsamen Audioworker. */
    bool request(Action action);
    /** @brief PLAY schaltet während der Wiedergabe kurz die Titelwiederholung, gehalten ab 800 ms die ganze Folge. */
    bool playGesture(bool held);
    /** @brief Ändert ausschließlich den Wiederholmodus, ohne Wiedergabe oder Ordnerauftrag auszulösen. */
    bool setRepeatMode(RepeatMode mode);
    /** @brief Gemeinsamer flüchtiger Wiederholmodus für Geräte- und Webbedienung. */
    RepeatMode repeatMode() const { return m_repeatMode; }
    /**
     * @brief Schaltet die Zufallswiedergabe. Einschalten beginnt einen neuen Verlauf und startet sofort einen zufälligen Titel der ganzen Karte, die Suche läuft im SD-Worker. Ausschalten lässt den laufenden Titel weiterspielen.
     * @return false, wenn keine bereite Karte da ist oder der SD-Worker die Suche nicht annimmt.
     */
    bool setShuffle(bool enabled);
    /** @brief Flüchtiger Zufallszustand für Geräte- und Webbedienung. Stopp, Quellenwechsel, Kartenwechsel und eine Auswahl im Browser schalten ihn aus. */
    bool shuffle() const { return m_shuffle; }
    /** @brief Gewählter Titel, ohne Aussage über erfolgreiche Wiedergabe. */
    const SdFileEntry *selected() const { return m_current < m_count ? &m_tracks[m_current] : nullptr; }
    /** @brief Zahl der Dateien in der übernommenen Ordnerfolge. */
    size_t count() const { return m_count; }
    /** @brief Nullbasierte Auswahl innerhalb der Ordnerfolge. */
    size_t current() const { return m_current; }
    /** @brief Angeforderter Browserordner, unabhängig vom gewählten Titel. */
    const char *browsePath() const { return m_path; }

private:
    static constexpr uint8_t MAX_SHUFFLE_ATTEMPTS = 12; ///< Suchen je Titel, solange nur Titel aus dem Verlauf gefunden werden
    static constexpr uint8_t MAX_SHUFFLE_FAILURES = 5;  ///< Nicht abspielbare Titel in Folge, nach denen die Zufallswiedergabe endet
    /** @brief Inhalt von m_shuffleNext: leer, ein Titel aus dem Verlauf als Ersatz oder der nächste Titel. */
    enum class ShuffleNext : uint8_t { None, Spare, Ready };
    bool play();
    void cancelFolder();
    /** @brief Stellt eine Zufallssuche oder schließt sich der laufenden an. @param start Der Fund startet sofort, die Statuszeile meldet die Suche. */
    bool requestShuffle(bool start);
    /** @brief Wertet ein Suchergebnis aus. Ein Titel aus dem Verlauf ist nur Ersatz, solange weitere Suchen möglich sind. */
    void acceptShuffle(const SdRandomSnapshot &pick);
    /** @brief Hängt m_shuffleNext an den Verlauf und spielt ihn. Steht er schon darin, rückt er ans Ende. Ein voller Verlauf verliert seinen ältesten Eintrag. */
    void startShuffle();
    /** @brief Spielt den nächsten Titel im Verlauf, sonst den bereitliegenden oder sucht einen. */
    bool nextShuffle();
    /** @brief Zählt einen nicht abspielbaren Titel und springt weiter. Nach MAX_SHUFFLE_FAILURES in Folge endet die Zufallswiedergabe. */
    void skipShuffle();
    /** @brief Beendet die Zufallswiedergabe und entwertet eine laufende Suche. Der Verlauf bleibt als Titelfolge erhalten. */
    void stopShuffle();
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
    bool m_shuffle = false, m_shuffleStart = false;       ///< Zufallswiedergabe aktiv, wird nicht gespeichert. Der nächste Fund startet sofort
    ShuffleNext m_shuffleNextState = ShuffleNext::None;   ///< Gültigkeit von m_shuffleNext
    uint8_t m_shuffleAttempts = 0, m_shuffleFailures = 0; ///< Suchen für den nächsten Titel. Nicht abspielbare Titel in Folge, ein spielender Titel setzt auf 0
    uint32_t m_shufflePick = 0;                           ///< Kennung der laufenden Suche im SD-Worker, 0 = keine
    SdFileEntry m_shuffleNext;                            ///< Gefundener nächster Titel oder Ersatz
    char m_path[256] = "/";
};

#endif
