# Picardio

> **V1/V2-Teststand:** Dieser Quellstand bereitet CST3530-Unterstützung und einen USB-Webflasher vor. Der kurze V1-Bediencheck und das Webflasher-Update auf V1 sind bestätigt. V2 und die Erstinstallation auf einem Werksgerät sind noch nicht am Gerät geprüft. Ablauf und Rückmeldung stehen im [Nutzertest](webflasher/testplan.html). Die folgende Produktdokumentation beschreibt weiterhin den regulären V1-Stand v26.11.24.

**Testversion installieren:** [Webflasher öffnen](https://diylab-de.github.io/Picardio/) · [Nutzertest und Rückmeldung](https://diylab-de.github.io/Picardio/testplan.html) · [Testrelease v26.12.06-v2-test.1](https://github.com/DIYLAB-DE/Picardio/releases/tag/v26.12.06-v2-test.1)

[Dokumentation](#dokumentation) | [Erstinstallation](docs/Picardio-Ersteinrichtung.md) | [Bedienung](docs/Bedienung.md) | [Radio und Musik](docs/Radio-und-Musik.md) | [Gerät und Anschlüsse](docs/Geräte-und-Anschlüsse.md)

**Make it play.** Picardio ist ein kompaktes Internetradio mit SD-Musikplayer für das **Waveshare ESP32-S3-Touch-LCD-2.8 V1**, Hersteller-SKU **27690**. Die LCARS-Oberfläche nutzt das 240 × 320 Pixel große Touchdisplay im Hochformat. Gerät und Weboberfläche sprechen Deutsch und Englisch.

> **Vor dem Kauf die Revision prüfen:** Unterstützt wird **V1 mit CST328**. Die neuere **V2 mit CST3530 wird noch nicht unterstützt**. Die SKU allein unterscheidet diese Revisionen nicht. Hinweise zur Beschaffung stehen unter [Gerät und Anschlüsse](docs/Geräte-und-Anschlüsse.md#das-passende-board).

[![Picardio mit laufendem Radio und zwei angeschlossenen Lautsprechern](docs/bilder/geraet/picardio.jpg)](docs/bilder/geraet/picardio.jpg)

Herstellerunterlagen: [Waveshare-Wiki](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8) und [Schaltpläne, Zeichnungen und Beispiele](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8/Resources-And-Documents). Bezugsquelle des verwendeten Boards: [BerryBase, Artikel WS-27690](https://www.berrybase.de/waveshare-esp32-s3-2.8-display-240x320-5-punkt-touch-wifi-ble-5-dual-core-240-mhz-16mb).

## Ein Blick auf die Oberfläche

| Hauptscreen | Radio | SD-Player |
| --- | --- | --- |
| [![Hauptscreen](docs/bilder/bedienung/hauptscreen.png)](docs/bilder/bedienung/hauptscreen.png) | [![Radio](docs/bilder/bedienung/radio.png)](docs/bilder/bedienung/radio.png) | [![SD-Player](docs/bilder/bedienung/sd-player.png)](docs/bilder/bedienung/sd-player.png) |

Die Gerätebilder zeigen die echte Darstellung mit 240 × 320 Pixeln. Ein Klick öffnet das vollständige Bild. Private Netzwerkangaben sind abgedeckt. Weitere Ansichten stehen in der [Bedienung](docs/Bedienung.md) und unter [Radio und Musik](docs/Radio-und-Musik.md).

## Was enthalten ist

- Internetradio mit 70 Senderplätzen, Favoriten, Titelinformationen und Stereo-Pegelanzeige.
- SD-Player mit Ordnerbrowser, Albumfolgen, Pause, Titelwechsel sowie Titel- und Listenwiederholung.
- Cover aus `folder.jpg` oder eingebetteten Bildern.
- Hauptscreen mit Uhr und Datum, Zeitabgleich über WLAN und integrierter RTC.
- Automatische Drehung zwischen den beiden Hochformatlagen.
- Gespeicherte Sprache, Lautstärke und Helligkeit. Die Standardlautstärke bei der Erstinstallation beträgt **50 von 100**.
- Webportal für Handy und Desktop mit Sendereditor, Sortierung, JSON-Import und -Export, Coverupload und Bildschirmaufnahme.
- WLAN-Einrichtung im Browser, deutsche und englische Startbegrüßung sowie ein kurzer Tastenton.

## Dokumentation

| Thema | Anleitung |
| --- | --- |
| Installieren und aktualisieren | [Windows, Linux und macOS mit VS Code/PlatformIO](docs/Picardio-Ersteinrichtung.md), [PDF herunterladen](docs/Picardio-Ersteinrichtung.pdf) |
| Gerät bedienen | [Hauptscreen, Einstellungen und WLAN](docs/Bedienung.md) |
| Radio und SD-Musik | [Sender, Favoriten, Ordner, Cover und Wiederholung](docs/Radio-und-Musik.md) |
| Browser | [Weboberfläche und Senderverwaltung](docs/Weboberfläche.md) |
| Hardware | [Technische Daten, Anschlüsse und RTC-Stützbatterie](docs/Geräte-und-Anschlüsse.md) |
| Probleme eingrenzen | [Fehlerhilfe](docs/Fehlerhilfe.md) |
| Versionen und Herkunft | [Änderungen](docs/Änderungen.md), [Lizenzen und Herkunft](docs/LIZENZEN.md) |

## Quellcode bauen

Vorausgesetzt sind Git und PlatformIO. Die [Erstinstallation](docs/Picardio-Ersteinrichtung.md) erklärt die vollständige Einrichtung einschließlich der Startbegrüßungen.

```sh
pio run -e picardio_esp32s3
pio run -e picardio_esp32s3 -t buildfs
```

Festgelegt sind pioarduino **55.03.37**, Arduino-ESP32 **3.3.7**, LovyanGFX **1.2.36** und [audio-lite **v0.2.0**](https://github.com/DIYLAB-DE/audio-lite/tree/v0.2.0). Die Audio-Bibliothek wird beim Build über Git bezogen.

## Grenzen dieser Fassung

Picardio unterstützt das V1-Board. Bluetooth-Audio und Firmwareupdates über das Webportal sind nicht enthalten. Eine SD-Karte muss mit FAT32 formatiert sein. Opus wird nicht unterstützt. Einzelne eingebettete Cover können fehlen. Als Alternative eignet sich eine `folder.jpg` im Musikordner.

Die RTC besitzt einen Anschluss für eine passende wiederaufladbare Stützbatterie. Anschluss und Auswahl stehen unter [RTC und Stützbatterie](docs/Geräte-und-Anschlüsse.md#rtc-und-stützbatterie). Ein bestimmter Akkutyp und der Betrieb nach vollständiger Trennung der Hauptversorgung sind noch nicht bestätigt.

## Lizenz

Der Picardio-Quellcode steht unter der [GNU General Public License Version 3 (GPL-3.0)](LICENSE). Fremde Bestandteile, Schriften und Audioressourcen behalten ihre jeweiligen Lizenzbedingungen und Urhebervermerke, siehe [Lizenzen und Herkunft](docs/LIZENZEN.md).

[Nach oben](#picardio) | [Dokumentation](#dokumentation) | [Erstinstallation](docs/Picardio-Ersteinrichtung.md)
