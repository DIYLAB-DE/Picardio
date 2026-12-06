# Änderungen

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Änderungen

## v26.12.06-v2-test.1, Testversion

Diese Testversion richtet sich an Besitzer des Waveshare ESP32-S3-Touch-LCD-2.8 V2. [Webflasher](https://diylab-de.github.io/Picardio/) und [Nutzertest](https://diylab-de.github.io/Picardio/testplan.html) führen durch Installation und Rückmeldung.

### Neu

- Experimentelle CST3530-Anbindung für V2 mit automatischer Auswahl zwischen CST328 und CST3530.
- USB-Webflasher mit Prüfung der Firmwaredateien, Datenerhalt bei erkanntem Picardio-Layout und Sicherung vor einer Erstinstallation.
- Gefiltertes Touchprotokoll zum Speichern und Weitergeben bei Problemen.

### Bekannt und offen

- V2-Hardware und Erstinstallation auf einem Werksgerät sind noch nicht bestätigt.
- Der kurze V1-Bediencheck und das Webflasher-Update auf V1 sind bestätigt.
- Die Modelle 2.8B und 2.8C sind nicht geeignet. Die bisherige Produktdokumentation und PDF beschreiben den regulären V1-Stand.

## v26.11.24

Erste Fassung von Picardio für das Waveshare ESP32-S3-Touch-LCD-2.8 V1 mit CST328.

### Neu

- Deutsche und englische LCARS-Oberfläche für Gerät und Browser.
- Internetradio mit 70 Senderplätzen, Favoriten, Titelinformationen und Stereo-Pegelanzeige.
- SD-Player mit Ordnerbrowser, Coveranzeige, Pause, Titelwechsel und Wiederholung.
- Webportal mit Sendereditor, Sortierung, JSON-Import und -Export, Coverupload und PNG-Bildschirmaufnahme.
- Hauptscreen mit Uhr und Datum, NTP-Abgleich, integrierter RTC und automatischer Drehung zwischen den beiden Hochformatlagen.
- WLAN-Einrichtung im Browser, Startbegrüßungen sowie gespeicherte Sprache, Lautstärke und Helligkeit.
- Deutsche Dokumentation mit Geräte- und Webaufnahmen sowie einer PDF zur Erstinstallation.

### Geändert

- Gemeinsame Audio-Bibliothek audio-lite v0.2.0 als festgelegte Abhängigkeit.
- Standardlautstärke 50 von 100, auch bei der Erstinstallation. Gültige gespeicherte Werte bleiben erhalten.

### Behoben

- Sender- und SD-Listen im Webportal werden nach einem Geräteneustart neu geladen.
- Nach dem Start eines SD-Ordners führt die Zurücknavigation wieder zum direkten Elternordner.
- Eine fehlgeschlagene Sprachspeicherung nimmt einen unbestätigten Wert zurück und zeigt Speicherfehler an.

### Bekannt und offen

- V2 mit CST3530 wird noch nicht unterstützt.
- Einzelne eingebettete Cover können fehlen. `folder.jpg` ist eine Alternative.
- Ein konkreter RTC-Stützakku und der Betrieb nach vollständiger Versorgungstrennung sind noch nicht bestätigt.
- Bluetooth-Audio, Opus und Firmwareupdates über das Webportal sind nicht enthalten.

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Erstinstallation](Picardio-Ersteinrichtung.md) | [Lizenzen](LIZENZEN.md)
