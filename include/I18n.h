#ifndef PICARDIO_I18N_H
#define PICARDIO_I18N_H

#include <cstdint>

/** @brief Unterstützte Sprachen der Geräte- und Weboberfläche. */
enum class Language : uint8_t
{
    German,  ///< Deutsch
    English  ///< Englisch
};

/** @brief Gemeinsame Anwendertexte, Reihenfolge entspricht dem Textkatalog. */
enum class UiText : uint16_t
{
    Home,                ///< Hauptscreen
    Radio,               ///< Internetradio
    SdPlayer,            ///< Wiedergabe von der SD-Karte
    Settings,            ///< Einstellungen
    Stations,            ///< Senderliste
    Favorites,           ///< Favoritenfilter
    AllStations,         ///< Vollständige Senderliste
    NowPlaying,          ///< Laufende Wiedergabe
    LastPlayed,          ///< Zuletzt gewählte Quelle
    KeepsPlaying,        ///< Wiedergabe während der Listenauswahl
    PreviousStation,     ///< Vorigen Sender starten
    NextStation,         ///< Nächsten Sender starten
    PreviousTrack,       ///< Vorigen Titel starten
    NextTrack,           ///< Nächsten Titel starten
    Playlist,            ///< Wiedergabeliste
    Play,                ///< Wiedergabe starten
    Pause,               ///< Dateiwiedergabe pausieren
    Stop,                ///< Wiedergabe beenden
    Back,                ///< Zur vorherigen Ansicht
    Save,                ///< Änderungen speichern
    Cancel,              ///< Änderungen verwerfen
    Volume,              ///< Lautstärke
    Brightness,          ///< Displayhelligkeit
    Language,            ///< Sprachwahl
    German,              ///< Deutscher Sprachname
    English,             ///< Englischer Sprachname
    Wifi,                ///< WLAN-Einstellungen
    Connecting,          ///< Verbindungsaufbau
    Connected,           ///< Verbindung hergestellt
    Disconnected,        ///< Keine Verbindung
    ConnectionFailed,    ///< Verbindungsaufbau fehlgeschlagen
    NoStations,          ///< Leere Senderliste
    NoSdCard,            ///< Keine nutzbare SD-Karte
    NoTracks,            ///< Leere Titelliste
    NoPlayback,          ///< Keine laufende Wiedergabe
    PlaylistEnded,       ///< Wiedergabeliste beendet
    RepeatTrack,         ///< Titelwiederholung
    RepeatPlaylist,      ///< Wiederholung der Wiedergabeliste
    Off,                 ///< Ausgeschaltete Funktion
    On,                  ///< Eingeschaltete Funktion
    TimeUnavailable,     ///< Uhrzeit noch nicht verfügbar
    Sound,               ///< Klangeinstellungen
    Display,             ///< Anzeigeeinstellungen
    About,               ///< Geräteinformationen
    HardwareTest,        ///< Erste Display- und Touchprüfung
    TouchInstruction,    ///< Bedienhinweis der Hardwareprüfung
    TouchDetected,       ///< Touchcontroller erfolgreich gestartet
    TouchUnavailable,    ///< Touchcontroller nicht nutzbar
    TouchFieldsDone,      ///< Alle vier Prüffelder berührt
    ServiceError,        ///< Hardwaredienst konnte nicht starten
    Quieter,             ///< Lautstärke verringern
    Louder,              ///< Lautstärke erhöhen
    RadioReady,          ///< Radio wartet auf Start
    RadioUpdating,       ///< Start oder Stopp wird übernommen
    RadioWaitingWifi,    ///< Start wartet auf WLAN
    RadioConnecting,     ///< Streamverbindung wird aufgebaut
    RadioBuffering,      ///< Verbunden, noch kein frisches PCM
    RadioPlaying,        ///< Frische dekodierte PCM-Blöcke bestätigt
    RadioError,          ///< Streamstart oder Wiedergabe fehlgeschlagen
    RadioVolume,         ///< Angewandter Softwarepegel, Format mit unsigned
    SdChecking,          ///< Karte wird eingebunden und gelesen
    SdReady,             ///< Karte und Stammverzeichnis lesbar
    SdUnavailable,       ///< Karte fehlt oder lässt sich nicht einbinden
    SdReadError,         ///< Fehler beim Lesen einer eingebundenen Karte
    SdCapacity,          ///< Kapazität in MiB und Bedienhinweis, Format mit unsigned long
    SdRetry,             ///< Erneute Kartenprüfung durch Antippen
    CompactPrevious,     ///< Voriger Sender auf kleiner Taste
    CompactNext,         ///< Nächster Sender auf kleiner Taste
    RadioStart,          ///< Radio starten auf kleiner Taste
    AllCompact,          ///< Ungefilterte Senderliste auf kleiner Taste
    NoFavorites,         ///< Leerer Favoritenfilter
    StationsLoading,     ///< Senderliste noch nicht bereit
    FavoriteAdd,         ///< Aktuellen Sender als Favorit speichern
    FavoriteRemove,      ///< Aktuellen Favoriten entfernen
    FavoriteSaving,      ///< Favoritenänderung wird geschrieben
    FavoriteSaved,       ///< Favoritenänderung bestätigt
    FavoriteError,       ///< Favoritenänderung fehlgeschlagen
    TitleRadio,          ///< LCARS-Überschrift Radio
    TitleHome,           ///< Einheitliche LCARS-Überschrift des Hauptscreens
    TitleStations,       ///< LCARS-Überschrift Senderliste
    TitleFavorites,      ///< LCARS-Überschrift Favoriten
    TitleControls,       ///< Lautstärke und Sprache
    RailList,            ///< Senderliste innerhalb der Radioansicht
    RailFavorites,       ///< Favoriten innerhalb der Radioansicht
    RailControls,        ///< Schmale Bedientaste
    RailAll,             ///< Ungefilterte Senderliste
    NoMetadata,          ///< Stream liefert noch keine Titelinformationen
    RetryPlayback,       ///< Hinweis nach einem Streamfehler
    SelectedStation,     ///< Angeforderter, noch nicht als laufend bestätigter Sender
    FavoriteSingular,    ///< Favoritenkennzeichnung eines Listeneintrags
    MeterLeft,           ///< Linker Programmpegel
    MeterRight,          ///< Rechter Programmpegel
    RailSd,
    TitleSdPlayer,
    TitleFiles,
    ParentFolder,
    FileLoading,
    FileError,
    FileFinished,
    SelectFile,
    PlayerReady,        ///< SD-Player wartet ohne ausgewählten Titel
    SelectMusic,        ///< Einmaliger Hinweis im leeren Player
    BrowserEmpty,
    BrowserLimited,
    BrowserSkipped,
    SdActive,
    RadioActive,
    FileStopped,
    OpenFolder,
    FolderLoading,
    FolderEmpty,
    NoDirectTracks,
    OpenSubfolder,
    CoverLoading,
    CoverMissing,
    IpAddress,
    RailHome,            ///< Hauptscreen im schmalen Menü
    SelectedSource,      ///< Zuletzt zur Wiedergabe gewählte Quelle
    OpenRadio,           ///< Radioansicht öffnen, ohne Wiedergabebefehl
    OpenPlayer,          ///< SD-Ansicht öffnen, ohne Wiedergabebefehl
    TimeSynchronizing,   ///< Noch keine bestätigte Netzzeit
    TimeBerlin,          ///< Gültige Ortszeit in Europe/Berlin
    TimeOffline,         ///< Bereits gestellte Systemuhr läuft ohne WLAN
    HomeDateFormat,      ///< Wochentag, Tag, Monat und Jahr
    Sunday,
    Monday,
    Tuesday,
    Wednesday,
    Thursday,
    Friday,
    Saturday,
    January,
    February,
    March,
    April,
    May,
    June,
    July,
    August,
    September,
    October,
    November,
    December,
    WebConnecting,
    WebOffline,
    WebConnected,
    WebBusy,
    WebInvalid,
    WebRejected,
    WebUncertain,
    WebDenied,
    WebNotFound,
    WebChanged,
    WebRequested,
    WebPreview,
    WebNavigation,
    WebLive,
    WebRadioHint,
    WebSdHint,
    WebFolderPlay,
    WebFolder,
    WebFile,
    WebRefresh,
    WebSettingsHint,
    WebSaved,
    WebCover,
    WebUpload,
    WebUploadHint,
    WebUploadTarget,
    WebUploadChoose,
    WebUploadSend,
    WebUploadReceiving,
    WebUploadWorking,
    WebUploadSaved,
    WebUploadCancelled,
    WebUploadExists,
    WebUploadInvalid,
    WebUploadError,
    WebUploadCard,
    WebUploadRecovery,
    WebUploadPending,
    WebUploadUnknown,
    WebUploadNoFolder,
    WebSearch,
    WebNoResults,
    WebFavoriteAdd,
    WebFavoriteRemove,
    WebNoImage,
    WebStationEdit,
    WebStationEditor,
    WebStationShort,
    WebStationName,
    WebStationUrl,
    WebStationHint,
    WebStationUrlHint,
    WebStationBytes,
    WebStationInvalid,
    WebStationChanged,
    WebStationReload,
    WebStationSaved,
    WebStationError,
    WebStationUnknown,
    WebStationClose,
    WebStationStored,
    WebListSort,
    WebListExport,
    WebListImport,
    WebListPreview,
    WebListHint,
    WebListFrom,
    WebListTo,
    WebListMove,
    WebListEmpty,
    WebListSlot,
    WebListChanged,
    WebListSaved,
    WebListInvalid,
    WebListSize,
    WebListReplace,
    WebListDetached,
    WebListExported,
    WebListPrevious,
    WebListFile,
    WebListIdentity,
    WebListUrlHint,
    WebListEmptyPlural,
    WifiSetupTitle,
    WifiSetupStart,
    WifiSetupStop,
    WifiSetupHint,
    WifiSetupNetwork,
    WifiSetupKey,
    WifiSetupAddress,
    WifiSetupWarning,
    WifiSetupMinutes,
    WifiSetupFailed,
    WifiWebSsid,
    WifiWebPassword,
    WifiShowPassword,
    WifiHidePassword,
    WifiWebOpen,
    WifiWebApply,
    WifiWebTesting,
    WifiWebSaved,
    WifiWebFailed,
    WifiWebStorage,
    WifiWebInvalid,
    WifiWebChanged,
    WifiWebUnknown,
    WifiWebRetry,
    WifiSetupRadioWarning,
    WifiSetupSdHint,
    WifiWizardTitle,
    WifiWizardHint,
    WifiScan,
    WifiScanning,
    WifiScanEmpty,
    WifiScanFailed,
    WifiScanBusy,
    WifiChoose,
    WifiManual,
    WifiSecured,
    WifiOpenNetwork,
    WifiScanLimited,
    WifiRestartTitle,
    WifiRestartCountdown,
    WifiRestarting,
    WifiReadyHint,
    WifiSignalStrong,
    WifiSignalGood,
    WifiSignalWeak,
    WifiTimeLeft,
    Repeat,
    RepeatOff,
    RepeatOne,
    RepeatAll,
    DisplaySettings,
    BrightnessHint,
    BrightnessCurrent,
    Screenshot,
    ScreenshotSave,
    ScreenshotHint,
    ScreenshotBusy,
    ScreenshotUnavailable,
    ScreenshotDownloaded,
    Greeting,            ///< Einmalige Begrüßung aus dem internen Flash
    WifiMac,
    WifiMacHint,
    WifiMacCopy,
    WifiMacCopied,
    WifiMacCopyFailed,
    WifiMacUnavailable,
    Shuffle,             ///< Zufallswiedergabe von der ganzen Karte
    Count                ///< Anzahl der Texte, kein gültiger Schlüssel
};

namespace I18n
{
    /**
     * @brief Liefert einen Anwendertext ohne Allokation oder Änderung der Spracheinstellung.
     * @param key Textschlüssel, ungültige Werte liefern einen leeren Text.
     * @param language Gewünschte Sprache, ungültige Werte fallen auf Deutsch zurück.
     * @return Dauerhaft gültiger, nullterminierter UTF-8-Text.
     */
    const char *text(UiText key, Language language);
}

#endif
