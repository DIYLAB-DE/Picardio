# Änderungen

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Änderungen

## v26.12.16

Picardio unterstützt jetzt die Boardversionen V1 und V2 und lässt sich mit dem [Webflasher](https://diylab-de.github.io/Picardio/) direkt aus dem Browser installieren und aktualisieren.

### Neu

- Boardversion V2: Picardio wählt beim Start selbst zwischen dem Touchcontroller CST328 der Boardversion V1 und CST3530 der Boardversion V2.
- Webflasher für Installation und Update über USB im Browser. Er prüft die Firmwaredateien und die geschriebenen Daten, erhält bei einem Update WLAN-Einstellungen, Lautstärke und Sender und sichert vor einer Erstinstallation den ganzen Speicher des Boards. Smartphones und Tablets sind gesperrt. Für Chrome aus Flatpak unter Linux nennt die Hilfe der Seite den passenden Start.
- Gefiltertes Touchprotokoll im Webflasher zum Speichern und Weitergeben bei Problemen.
- Zufallswiedergabe im SD-Player mit eigener Taste, auch in der Weboberfläche schaltbar. Sie wählt Titel von der ganzen Karte, Weiter und Zurück bewegen sich durch die gespielten Titel. Nach einem Neustart ist sie aus.
- Sendernamen, Streamtitel, SD-Titel sowie Datei- und Ordnernamen auch in kyrillischer Schrift, für Russisch und Ukrainisch einschließlich Ґ, № und ʼ. Ein Kurzname fasst höchstens 11 kyrillische Buchstaben.

### Geändert

- Beschriftungen, Überschriften und Sendernamen stehen am Gerät und in der Weboberfläche in der Schrift Oswald.
- Die Navigationstaste zum SD-Player heißt in der Weboberfläche wie am Gerät SD.
- Die obere Tastenreihe des SD-Players steht bündig über den Wiedergabetasten.
- Werksliste: JazzRadio 106.8, Flux 90s und Flux BoomFM haben neue Adressen, Flux BoomFM spielt jetzt BoomFM Classics. Flux 2000er und Indie Disco sind neu, Rasta Radio und Berlin Bohème entfallen. Die Werksliste gilt nur für ein Picardio ohne gespeicherte Senderliste.
- Audio-Bibliothek audio-lite v0.5.0.

### Behoben

- WAV-Dateien mit 24 Bit und hoher Abtastrate spielen auch mit erweitertem Dateikopf. Jede WAV-Datei spielt bis zum Ende und zeigt ihre richtige Spieldauer.
- MP3-Dateien mit älteren ID3-Tags zeigen bei Titeln mit Umlauten oder ß keinen Zeichensalat mehr. Ist der Titel nicht lesbar, erscheint der Dateiname ohne Tracknummer und Endung.
- An den runden Ecken der Pause-Taste, der Zufallstaste und der Taste der WLAN-Einrichtung bleibt nach einem Farbwechsel kein Rand der vorigen Farbe mehr stehen.

### Bekannt und offen

- FLAC-Dateien mit 96 kHz und 24 Bit können stocken. WAV in derselben Auflösung läuft flüssig.
- Ein Zurücksetzen der Senderliste auf die Werksliste gibt es noch nicht. Neue Adressen lassen sich im Sendereditor eintragen oder mit einer Senderliste importieren.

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
