# Lizenzen und Herkunft

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Lizenzen und Herkunft

Diese Übersicht nennt die Projektlizenz sowie die Lizenzen und Herkunft der verwendeten Bibliotheken und Ressourcen.

## Projektlizenz

Der Picardio-Quellcode steht unter der GNU General Public License Version 3 (GPL-3.0). Der vollständige, unveränderte Lizenztext steht in [LICENSE](../LICENSE) im Hauptverzeichnis.

Fremde Bestandteile, Schriften und Audioressourcen behalten ihre jeweiligen Lizenzbedingungen und Urhebervermerke. Die Projektlizenz ersetzt diese Angaben nicht. Die folgenden Abschnitte dokumentieren ihre Herkunft und Lizenztexte.

## Audio und Grafik

| Bestandteil | Quelle und Stand | Hinweise |
|---|---|---|
| audio-lite | [DIYLAB-DE/audio-lite v0.5.0](https://github.com/DIYLAB-DE/audio-lite/tree/v0.5.0), Commit `f4bdfc416e968bcd979af4f051ea049c97b7b278` | Feste PlatformIO-Abhängigkeit. Herkunft, Änderungen und Komponentenlizenzen stehen im Bibliothekspaket |
| LovyanGFX | [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX), Version 1.2.36 | Unveränderte PlatformIO-Abhängigkeit, Lizenztexte im Bibliothekspaket |
| Arduino-ESP32 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32), Version 3.3.7 über pioarduino 55.03.37 | Board-, WLAN-, NVS-, SD- und ESP-IDF-Anbindung mit den mitgelieferten Lizenzhinweisen |

audio-lite basiert auf ESP32-audioI2S 3.4.7 von Wolle / schreibfaul1 am Commit `59bf36b214580ad2d1157748cd0268c9376d6640`. Picardios optionaler Ausgangsmixer und die M4A-Grenzprüfung sind Bestandteil der zentralen Bibliothek. Eine zusätzliche Kopie unter `lib/audio-lite` ist nicht enthalten.

Die Bibliothek nennt GPL-3.0 als Projektlizenz. Die ergänzenden Bedingungen und Vermerke der Decoder bleiben maßgeblich, siehe [audio-lite: Lizenzübersicht](https://github.com/DIYLAB-DE/audio-lite/blob/v0.5.0/docs/LICENSES.md), [Herkunft](https://github.com/DIYLAB-DE/audio-lite/blob/v0.5.0/docs/PROVENANCE.md) und [Änderungen gegenüber Upstream](https://github.com/DIYLAB-DE/audio-lite/blob/v0.5.0/docs/UPSTREAM.md). Die Lizenzübersicht enthält auch die dokumentierte Helix-Herkunft und deren verbleibende Einordnung.

## Hardware, Schriften und Audioressourcen

Die V1-Boarddaten stammen aus den [Waveshare-Unterlagen zum ESP32-S3-Touch-LCD-2.8](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8). Das gelesene V1-Beispielpaket hatte SHA-256 `db9fb7ebb8ef773cc1218658c6a2e3d8adc5bb3883e360256a3acb16d073a773`. CST328-, RTC- und QMI8658-Anbindung sind eigene Implementierungen auf Grundlage der dokumentierten Register und Pins. Herstellerpakete und Hardwaremodelle werden nicht als eigene Quellen ausgegeben.

Oswald, Noto Sans und Dosis werden mit ihren SIL-OFL-Texten ausgeliefert. Herkunft, Versionen, Prüfsummen und Zeichenumfang stehen unter [assets/fonts](../assets/fonts/README.md). Oswald wurde laut den Metadaten von Google Fonts von Vernon Adams, Kalapi Gajjar und Cyreal gestaltet.

Die Startbegrüßungen sind mit [ElevenLabs](https://elevenlabs.io/) erzeugte Sprache, Stimme Brian. Die WAVs, die unveränderten Originalaufnahmen, die MP3-Ableitungen und ihre Prüfsummen stehen unter [assets/audio/startsound](../assets/audio/startsound/README.md). Der Tastenton wird in Picardio synthetisiert, siehe [assets/audio/keytone](../assets/audio/keytone/README.md). Audiodateien und Schriften erhalten durch das Beilegen eines Quellcodelizenztexts keine neue Herkunft oder pauschale Neulizenzierung.

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Gerät und Anschlüsse](Geräte-und-Anschlüsse.md)
