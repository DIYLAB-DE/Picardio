# Picardio: Erste Inbetriebnahme

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Erste Inbetriebnahme

**Stand: 16.12.2026.**

Version v26.12.16

Diese Anleitung führt von der passenden Hardware bis zur ersten Radiowiedergabe. Sie gilt für Windows, Linux und macOS. Am einfachsten installierst Du Picardio mit dem Webflasher direkt aus dem Browser, ohne Entwicklungsumgebung (Abschnitt 2). Wer die Firmware selbst aus dem Quellcode bauen möchte, folgt den Abschnitten 3 bis 7. Danach geht es für beide Wege mit dem WLAN weiter.

[Diese Anleitung als PDF herunterladen](Picardio-Ersteinrichtung.pdf)

## 1. Was Du brauchst

- **Waveshare ESP32-S3-Touch-LCD-2.8** mit 16 MB Flash und 8 MB OPI-PSRAM in der Boardversion **V1 mit CST328** oder **V2 mit CST3530**, SKU **27690**. Bei BerryBase lautet die Artikelnummer **WS-27690**.
- USB-C-Datenkabel und einen Computer mit Internetverbindung.
- Für den Webflasher Chrome, Edge, Opera oder Firefox ab Version 160 am Computer. Smartphones und Tablets sind dafür nicht vorgesehen.
- Passenden Lautsprecher am Board.
- Ein 2,4-GHz-WLAN für Internetradio und Zeitabgleich.
- Optional eine FAT32-formatierte microSD-Karte für eigene Musik.

> **Das Modell vor dem Kauf prüfen.** Picardio erkennt beim Start selbst, ob V1 oder V2 vorliegt. Die Modelle 2.8B und 2.8C sind andere Boards und nicht geeignet. [Boardversion, Bezugsquellen und Hersteller-Wiki](Geräte-und-Anschlüsse.md#das-passende-board)

Eine RTC-Stützbatterie ist optional. Sie ist nicht mit dem Hauptakku gleichzusetzen. Hinweise zu Anschluss und geeigneter Auswahl stehen unter [RTC und Stützbatterie](Geräte-und-Anschlüsse.md#rtc-und-stützbatterie).

## 2. Mit dem Webflasher installieren

Der [Webflasher](https://diylab-de.github.io/Picardio/) überträgt die fertige Firmware mit den Startbegrüßungen direkt aus dem Browser. Er prüft dabei Chip, Speichergröße und Partitionen des Boards und vergleicht am Ende die geschriebenen Daten.

1. Öffne am Computer den [Webflasher](https://diylab-de.github.io/Picardio/) in Chrome, Edge, Opera oder Firefox ab Version 160.
2. Verbinde das Board mit einem USB-C-Datenkabel. Trenne andere ESP32-Boards und schließe Programme, die einen seriellen Anschluss belegen.
3. Bestätige auf der Seite Dein Board und wähle **Verbinden**. Wähle im Fenster des Browsers den Anschluss, er heißt meist **USB JTAG/serial debug unit**.
4. Die Seite zeigt das gefundene Gerät und den Installationsweg. Läuft schon Picardio, ist es ein **Update**. **Installieren** ersetzt Anwendung und Startbegrüßungen, WLAN-Einstellungen, Lautstärke und Sender bleiben erhalten.
5. Trägt das Board eine andere Firmware, ist es eine **Erstinstallation**. **Werksfirmware sichern** liest zuerst den ganzen Speicher des Boards, das dauert einige Minuten. Speichere die Datei mit **Sicherung speichern** und bewahre sie auf, sie ist der einzige Weg zurück zur vorherigen Firmware. Danach wird **Installieren** frei.
6. Warte, bis die Seite **Fertig** meldet. Das Board startet neu. Bleibt der Bildschirm dunkel, drücke einmal **RESET** oder trenne kurz die Versorgung.

Antwortet das Board nicht: **BOOT gedrückt halten**, **RESET kurz drücken und loslassen**, dann **BOOT loslassen** und erneut verbinden. Der Anschluss kann im Downloadmodus anders heißen.

> **Linux mit Chrome aus Flatpak:** Zeigt die Auswahl des Browsers keinen Anschluss, fehlt diesem Chrome ein Leserecht. Beende Chrome über sein Menü ganz, ein geschlossenes Fenster allein reicht nicht. Starte es im Terminal mit `flatpak run --filesystem=/run/udev:ro com.google.Chrome` und öffne den Webflasher erneut. Das Leserecht gilt, bis Chrome beendet wird. Weitere Fälle stehen in der [Fehlerhilfe](Fehlerhilfe.md).

Nach der Installation geht es mit Abschnitt 8, WLAN einrichten, weiter.

## 3. Git, VS Code und PlatformIO installieren

Die Abschnitte 3 bis 7 beschreiben den Weg über den Quellcode. Wer mit dem Webflasher installiert hat, überspringt sie.

Installiere [Git](https://git-scm.com/downloads) und [Visual Studio Code](https://code.visualstudio.com/Download). Öffne in VS Code die Erweiterungen und installiere **PlatformIO IDE** von PlatformIO. Warte, bis dessen Einrichtung abgeschlossen ist. Starte VS Code danach bei Bedarf neu.

Die Erweiterung bringt PlatformIO Core mit. Ein zusätzlich installiertes PlatformIO ist für diesen Weg nicht nötig. Git wird auch dann benötigt, wenn Du Picardio als ZIP herunterlädst, denn die Audio-Bibliothek wird beim Build aus einem Git-Repository bezogen. [Offizielle PlatformIO-Anleitung](https://docs.platformio.org/en/latest/integration/ide/vscode.html)

| System | Darauf achten |
| --- | --- |
| Windows | Wähle einen kurzen lokalen Projektpfad, etwa `C:\Picardio`. Git bei der Installation für die Kommandozeile verfügbar machen |
| Linux | Git und gegebenenfalls das Paket für Python-venv über die Paketverwaltung installieren. Für den USB-Zugriff die offiziellen PlatformIO-udev-Regeln beachten |
| macOS | Die passende VS-Code-Ausgabe für Apple Silicon oder Intel verwenden. Nach einer Git-Installation die Verfügbarkeit im Terminal prüfen |

Unter Linux beschreibt die [PlatformIO-Anleitung für udev-Regeln](https://docs.platformio.org/en/latest/core/installation/udev-rules.html) die Einrichtung der Geräteberechtigungen. Nach Änderungen an Gruppenrechten kann eine neue Anmeldung nötig sein. VS Code nicht als Administrator oder root betreiben.

## 4. Das vollständige Projekt öffnen

Lade den Quellcode der gewünschten Version von [Picardio auf GitHub](https://github.com/DIYLAB-DE/Picardio) herunter und entpacke ihn vollständig. Öffne in VS Code den Ordner, in dem **platformio.ini** liegt. Einzelne Quelldateien reichen nicht aus.

Alternativ kannst Du nach der Veröffentlichung dieser Version das Repository klonen:

```sh
git clone --branch v26.12.16 https://github.com/DIYLAB-DE/Picardio.git
cd Picardio
```

PlatformIO erkennt das Projekt automatisch. Die Umgebung heißt **picardio_esp32s3**. Alle Einstellungen zu Flash, PSRAM, Bibliotheken und Partitionen stehen bereits in `platformio.ini`. Keine eigene Boardkonfiguration anlegen.

## 5. Firmware und Startbegrüßungen bauen

Öffne das **PlatformIO-Terminal** in VS Code. Damit stehen die folgenden `pio`-Befehle ohne zusätzliche PATH-Einrichtung zur Verfügung.

```sh
pio run -e picardio_esp32s3
pio run -e picardio_esp32s3 -t buildfs
```

Beim ersten Build lädt PlatformIO die festgelegten Pakete und Bibliotheken. Beide Befehle müssen mit **SUCCESS** enden. `buildfs` erzeugt den SPIFFS-Dateispeicher mit der deutschen und englischen Begrüßung. Dafür sind weder FFmpeg noch ein Zugang zur Spracherzeugung nötig. Das Webportal wird direkt in die Firmware eingebettet.

## 6. Board verbinden und Anschluss bestimmen

Verbinde ausschließlich das zu installierende Picardio-Board über USB mit dem Computer. Trenne andere ESP32-Boards für die erste Installation, damit kein falsches Gerät gewählt wird. Ein serieller Monitor darf den Anschluss während des Uploads nicht belegen.

```sh
pio device list
```

| System | Typische Anschlussbezeichnung |
| --- | --- |
| Windows | `COM5`, die tatsächliche Nummer kann abweichen |
| Linux | `/dev/ttyACM0`, bei mehreren Geräten eine andere Nummer |
| macOS | `/dev/cu.usbmodem...`, mit der tatsächlich angezeigten Kennung |

Das Board nutzt die native USB-Verbindung des ESP32-S3. Wenn kein Anschluss erscheint, zuerst Kabel, USB-Port und unter Linux die Zugriffsrechte prüfen. Nicht pauschal einen CH340-Treiber installieren.

## 7. Firmware und Dateisystem übertragen

Ersetze `PORT` in beiden Befehlen durch den zuvor ermittelten Anschluss, zum Beispiel `COM5` oder `/dev/ttyACM0`.

```sh
pio run -e picardio_esp32s3 -t upload --upload-port PORT
pio run -e picardio_esp32s3 -t uploadfs --upload-port PORT
```

Der erste Upload überträgt Anwendung und erforderliche Bootdateien mit der vorgesehenen Partitionstabelle. Der zweite Upload schreibt die Startbegrüßungen in SPIFFS. Die SD-Karte ist davon getrennt. Warte jeweils auf **SUCCESS**. Starte das Board anschließend bei Bedarf mit **RESET** neu.

Falls PlatformIO keine Verbindung aufbauen kann: **BOOT gedrückt halten**, **RESET kurz drücken und loslassen**, dann **BOOT loslassen**. Prüfe den USB-Anschluss erneut, er kann sich im Downloadmodus ändern. Wiederhole den Upload mit dem richtigen Anschluss.

Eine vorhandene andere Firmware wird dabei ersetzt. Ein vollständiges Löschen des Flashs ist für die normale Installation kein allgemeiner Pflichtschritt.

## 8. WLAN einrichten

Bei einer Erstinstallation ohne gespeichertes WLAN-Profil zeigt Picardio automatisch den Einrichtungszugang. Später öffnest Du **SETUP**, tippst auf das WLAN-Feld und startest dort die Einrichtung.

| WLAN am Gerät | Einrichtung im Browser |
| --- | --- |
| [![WLAN-Zugang am Display](bilder/bedienung/wlan-aktiv.png)](bilder/bedienung/wlan-aktiv.png) | [![WLAN-Portal](bilder/web/wlan-klein.jpg)](bilder/web/wlan.jpg) |

Private Netzwerkangaben sind in diesen Bildern abgedeckt.

1. Verbinde Handy oder Computer mit dem auf Picardio angezeigten WLAN. Verwende den ebenfalls angezeigten Schlüssel.
2. Öffne **http://192.168.4.1**. Halte die Verbindung zu Picardio, auch wenn Dein Betriebssystem vor fehlendem Internet warnt.
3. Wähle Dein eigenes 2,4-GHz-WLAN oder trage dessen Namen manuell ein. Gib das Passwort ein und bestätige die Verbindung.
4. Warte auf die Erfolgsmeldung. Picardio speichert erst nach erfolgreicher Verbindung und startet anschließend neu.
5. Verbinde Handy oder Computer wieder mit dem normalen WLAN.

Der Zugang bleibt höchstens zehn Minuten aktiv. Die Restzeit steht am Display. Eine fehlgeschlagene Einrichtung ersetzt kein funktionierendes gespeichertes Profil. Du kannst die Einrichtung am Display erneut starten.

## 9. Zum ersten Mal hören

Bei einer frischen Installation beträgt die Lautstärke **50 von 100**. Unter **SETUP** kannst Du sie mit Minus und Plus anpassen. Sprache und Lautstärke werden gespeichert.

Öffne **RADIO**. Tippe auf die mittlere Wiedergabetaste oder wähle einen Sender unter **LISTE**. Die äußeren Tasten wechseln den Sender. Die mittlere Taste beendet die laufende Wiedergabe. Auf dem Hauptscreen erscheinen Uhrzeit und Datum, sobald eine gültige Zeit vorliegt.

| Radio | Einstellungen |
| --- | --- |
| [![Radiowiedergabe](bilder/bedienung/radio.png)](bilder/bedienung/radio.png) | [![Einstellungen](bilder/bedienung/einstellungen.png)](bilder/bedienung/einstellungen.png) |

Für SD-Musik steckst Du eine FAT32-Karte mit Musikordnern ein und öffnest **SD**, dann **DATEIEN**. Weitere Funktionen erklärt [Radio und Musik](Radio-und-Musik.md).

## 10. Das Webportal öffnen

Unter **SETUP** zeigt das WLAN-Feld die lokale IP-Adresse. Öffne diese Adresse mit `http://` im Browser eines Geräts im selben Netzwerk. Die Adresse kann sich nach einer neuen Routerzuweisung ändern.

Das Portal bietet Radio, SD-Player und SETUP. Dort kannst Du Sender bearbeiten, Listen sichern, Cover hochladen und die Helligkeit einstellen. Es gibt keine separate Anmeldung. Verwende das Portal im vertrauenswürdigen lokalen Netzwerk und richte keine Portfreigabe ins Internet ein. [Weboberfläche im Detail](Weboberfläche.md)

## 11. Spätere Updates

Sichere Deine Senderliste zunächst mit **Exportieren** im Webportal und lies die [Änderungen](Änderungen.md) der neuen Version. Mit dem Webflasher verbindest Du das Board wie in Abschnitt 2, die Seite erkennt Picardio und bietet das **Update** an. Beim Weg über den Quellcode öffnest Du das vollständige Quellprojekt der neuen Version, baust es und überträgst die Anwendung mit dem Upload-Befehl aus Abschnitt 7.

Bei unveränderter Partitionierung bleiben WLAN-Profil, Sender und gültig gespeicherte Einstellungen erhalten. Das gilt auch für die Lautstärke, ein Update setzt einen vorhandenen Wert nicht pauschal auf 50. Lösche den Flash nicht als gewöhnlichen Updateschritt.

Der Webflasher ersetzt bei jedem Update auch die Startbegrüßungen. Beim Weg über den Quellcode ist ein erneuter **uploadfs** nötig, wenn die Begrüßungen fehlen oder die neue Version geänderte Startsound-Dateien mitbringt. Dabei wird die SPIFFS-Partition ersetzt. Musik auf der SD-Karte bleibt davon unberührt. Firmwareupdates über das Webportal sind in dieser Fassung nicht enthalten.

## 12. Wenn etwas nicht klappt

| Problem | Erste Prüfung |
| --- | --- |
| Git wird nicht gefunden | Git installieren, VS Code neu starten und den Build wiederholen |
| Build scheitert unter Windows an langen Pfaden | Projekt in einen kurzen lokalen Pfad verschieben |
| Upload kann den Port nicht öffnen | Richtigen Anschluss, Datenkabel und geschlossene serielle Monitore prüfen |
| Webflasher zeigt keinen Anschluss | Datenkabel prüfen und andere serielle Programme schließen. Chrome aus Flatpak unter Linux wie in Abschnitt 2 starten |
| Display zeigt ein Bild, reagiert aber nicht auf Touch | Boardmodell prüfen, 2.8B und 2.8C sind nicht geeignet. **Touchprotokoll lesen** im Webflasher zeigt den erkannten Touchcontroller |
| Keine Startbegrüßung | `buildfs` und `uploadfs` ausführen, Lautstärke prüfen |
| WLAN-Einrichtung nicht erreichbar | Mit dem am Display genannten Picardio-WLAN verbinden und `http://192.168.4.1` verwenden |
| Kein Radio | WLAN-Verbindung, Lautstärke, Lautsprecher und einen zweiten Sender prüfen |

Weitere Fälle stehen in der [Fehlerhilfe](Fehlerhilfe.md). Technische Daten und Originalunterlagen findest Du unter [Gerät und Anschlüsse](Geräte-und-Anschlüsse.md).

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Bedienung](Bedienung.md) | [PDF](Picardio-Ersteinrichtung.pdf)
