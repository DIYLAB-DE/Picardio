# Lizenzen und Herkunft

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Lizenzen und Herkunft

Picardio verwendet eine eigene Geräte- und Weboberfläche sowie selektiv übernommene Hilfsfunktionen. Die nachfolgende Übersicht nennt die Quellstände der übernommenen Bestandteile. Vorhandene Urhebervermerke und Lizenztexte bleiben erhalten.

## Projektlizenz

Der Picardio-Quellcode steht unter der GNU General Public License Version 3 (GPL-3.0). Der vollständige, unveränderte Lizenztext steht in [LICENSE](../LICENSE) im Hauptverzeichnis.

Fremde Bestandteile, Schriften und Audioressourcen behalten ihre jeweiligen Lizenzbedingungen und Urhebervermerke. Die Projektlizenz ersetzt diese Angaben nicht. Die folgenden Abschnitte dokumentieren ihre Herkunft und Lizenztexte.

## Audio und Grafik

| Bestandteil | Quelle und Stand | Hinweise |
|---|---|---|
| audio-lite | [DIYLAB-DE/audio-lite v0.2.0](https://github.com/DIYLAB-DE/audio-lite/tree/v0.2.0), Commit `f9eac26ea15d2faede3a1d3916d5a153ee6159da` | Feste PlatformIO-Abhängigkeit. Herkunft, Änderungen und Komponentenlizenzen stehen im Bibliothekspaket |
| LovyanGFX | [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX), Version 1.2.36 | Unveränderte PlatformIO-Abhängigkeit, Lizenztexte im Bibliothekspaket |
| Arduino-ESP32 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32), Version 3.3.7 über pioarduino 55.03.37 | Board-, WLAN-, NVS-, SD- und ESP-IDF-Anbindung mit den mitgelieferten Lizenzhinweisen |

audio-lite basiert auf ESP32-audioI2S 3.4.7 von Wolle / schreibfaul1 am Commit `59bf36b214580ad2d1157748cd0268c9376d6640`. Picardios optionaler Ausgangsmixer und die M4A-Grenzprüfung sind Bestandteil der zentralen Bibliothek. Eine zusätzliche Kopie unter `lib/audio-lite` ist nicht enthalten.

Die Bibliothek nennt GPL-3.0 als Projektlizenz. Die ergänzenden Bedingungen und Vermerke der Decoder bleiben maßgeblich, siehe [audio-lite: Lizenzübersicht](https://github.com/DIYLAB-DE/audio-lite/blob/v0.2.0/docs/LICENSES.md), [Herkunft](https://github.com/DIYLAB-DE/audio-lite/blob/v0.2.0/docs/PROVENANCE.md) und [Änderungen gegenüber Upstream](https://github.com/DIYLAB-DE/audio-lite/blob/v0.2.0/docs/UPSTREAM.md). Die Lizenzübersicht enthält auch die dokumentierte Helix-Herkunft und deren verbleibende Einordnung.

## Übernommene Bestandteile

Die folgenden Teilimporte stammen aus RetroRadioCrowPanel10, GPL-3.0, Quellcommit `91d18acba67c789ca7c78413fc89275a2dfbfa59`. Der unveränderte GPLv3-Text liegt unter [lizenzen/GPL-3.txt](lizenzen/GPL-3.txt). Das öffentliche Produktprojekt ist [RetroRadioCrowPanel](https://github.com/DIYLAB-DE/RetroRadioCrowPanel).

- `include/StringUtils.h`: Pointervariante von `safeCopy` und beide Varianten von `safeCopyUtf8`, mit angepasstem Header-Guard, Includes und Kommentaren.
- `include/StationsDefault.h`: übernommene Ausgangsliste mit 70 Plätzen. Die Erreichbarkeit sämtlicher externen Streamadressen wird damit nicht zugesichert.
- `include/StationManager.h` und `src/StationManager.cpp`: Datensatzformat 2, CRC-Prüfungen und Speicherung in zwei Flashständen. Picardio ergänzt eigene Synchronisierung, PSRAM-Puffer und die reduzierte Senderbedienung.
- `include/SdCardWatch.h`, `src/SdCardWatch.cpp` und `include/SystemEntries.h`: Kartenüberwachung und Filter für Systemeinträge. Vorhandene Herkunftsvermerke bleiben in den Dateien erhalten.
- `src/SdDirectory.cpp`: Text- und Pfadprüfung aus `src/FileExplorer.cpp`, in Picardios Datentypen und Grenzen eingebunden.
- `src/CoverImage.cpp` und `src/SdCoverService.cpp`: Bildsignaturen, Abmessungsgrenzen, Vorrang von `folder.jpg` und Coveraufbereitung aus dem Coverdienst. Picardio verwendet eigene feste Arbeitsflächen, Worker und Geräte-/Webgrößen.
- `web/app.js`: `jsonSyntaxError` aus `webui/index.html`, mit Picardios ergänzter Prüfung maskierter Objektschlüssel.

## Hardware, Schriften und Audioressourcen

Die V1-Boarddaten stammen aus den [Waveshare-Unterlagen zum ESP32-S3-Touch-LCD-2.8](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8). Das gelesene V1-Beispielpaket hatte SHA-256 `db9fb7ebb8ef773cc1218658c6a2e3d8adc5bb3883e360256a3acb16d073a773`. CST328-, RTC- und QMI8658-Anbindung sind eigene Implementierungen auf Grundlage der dokumentierten Register und Pins. Herstellerpakete und Hardwaremodelle werden nicht als eigene Quellen ausgegeben.

Antonio, Dosis und Noto Sans werden mit ihren SIL-OFL-Texten ausgeliefert. Herkunft, Versionen und Prüfsummen stehen unter [assets/fonts](../assets/fonts/README.md).

Die Startbegrüßungen sind mit [ElevenLabs](https://elevenlabs.io/) erzeugte Sprache, Stimme Brian. Die WAVs, die unveränderten Originalaufnahmen, die MP3-Ableitungen und ihre Prüfsummen stehen unter [assets/audio/startsound](../assets/audio/startsound/README.md). Der Tastenton wird in Picardio synthetisiert, siehe [assets/audio/keytone](../assets/audio/keytone/README.md). Audiodateien und Schriften erhalten durch das Beilegen eines Quellcodelizenztexts keine neue Herkunft oder pauschale Neulizenzierung.

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Gerät und Anschlüsse](Geräte-und-Anschlüsse.md)
