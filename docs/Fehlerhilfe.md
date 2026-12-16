# Fehlerhilfe

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Fehlerhilfe

## Build und Installation

| Symptom | Vorgehen |
| --- | --- |
| `git` nicht gefunden | Git installieren und VS Code neu starten. Auch ein ZIP-Projekt benötigt Git für audio-lite |
| PlatformIO erkennt das Projekt nicht | Den vollständigen Ordner mit `platformio.ini` öffnen |
| Pfad oder Dateiname zu lang unter Windows | Einen kurzen lokalen Projektpfad verwenden, zum Beispiel `C:\Picardio` |
| Download einer Abhängigkeit scheitert | Internetzugang und angegebene Fehler-URL prüfen. Danach denselben Build erneut starten |
| Serieller Anschluss fehlt | Datenkabel, anderen USB-Port und Geräteanzeige prüfen. Unter Linux die udev-Regeln beachten |
| Webflasher: „Verbinden“ bleibt gesperrt | Das Board auf der Seite bestätigen. Smartphones und Tablets sind nicht vorgesehen, einen Computer mit Chrome, Edge, Opera oder Firefox ab Version 160 verwenden |
| Webflasher: In der Auswahl des Browsers erscheint kein Anschluss | Wie bei „Serieller Anschluss fehlt“. Unter Linux zeigt Chrome aus Flatpak ohne ein zusätzliches Leserecht nie einen Anschluss. Chrome über sein Menü ganz beenden, ein geschlossenes Fenster allein reicht nicht. Dann im Terminal mit `flatpak run --filesystem=/run/udev:ro com.google.Chrome` starten und den Webflasher erneut öffnen. Das Leserecht gilt, bis Chrome beendet wird |
| Webflasher: Bildschirm bleibt nach der Installation dunkel | Am Board einmal RESET drücken oder die Versorgung kurz trennen |
| Anschluss bereits belegt | Andere serielle Monitore schließen und richtigen Port auswählen |
| Board lässt sich nicht flashen | BOOT halten, RESET kurz drücken, BOOT loslassen. Port erneut bestimmen |
| Startbegrüßung fehlt | Lautstärke prüfen, dann `buildfs` und `uploadfs` wie in der Anleitung ausführen |

Die vollständigen Befehle stehen in der [Erstinstallation](Picardio-Ersteinrichtung.md). Lösche nicht vorsorglich den gesamten Flash, dabei würden gespeicherte Daten verloren gehen.

## Display und Touch

Ein sichtbares Bild bei funktionslosem Touch kann auf ein nicht passendes Board hinweisen. Picardio unterstützt **V1 mit CST328** und **V2 mit CST3530** und erkennt die Boardversion beim Start selbst. Die Modelle 2.8B und 2.8C sind nicht geeignet. Prüfe die Rückseitenkennzeichnung und den [Herstellerhinweis](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8). **Touchprotokoll lesen** im [Webflasher](https://diylab-de.github.io/Picardio/) zeigt den erkannten Touchcontroller und speichert ein Protokoll ohne WLAN-Namen, Adressen und Dateipfade. Es lässt sich einer Fehlermeldung in den [GitHub-Issues](https://github.com/DIYLAB-DE/Picardio/issues) beilegen.

Die automatische Drehung arbeitet in zwei Hochformatlagen. Lege das Gerät nicht flach, wenn Du die Lageerkennung prüfen möchtest. Während einer Berührung bleibt die Orientierung stehen. Die Helligkeit lässt sich im Webportal unter SETUP einstellen.

## WLAN und Webportal

| Symptom | Vorgehen |
| --- | --- |
| Einrichtungsseite nicht erreichbar | Mit dem am Display genannten Picardio-WLAN verbinden und `http://192.168.4.1` öffnen |
| Handy wechselt zurück ins Heimnetz | Für die Einrichtung trotz fehlender Internetverbindung im Picardio-WLAN bleiben |
| Gewünschtes WLAN fehlt | 2,4-GHz-Betrieb prüfen, erneut suchen oder den Namen manuell eingeben |
| Verbindung wird abgewiesen | WLAN-Name und Passwort prüfen. Ein bestehendes Profil bleibt bei einem Fehlversuch erhalten |
| Einrichtungsnetz verschwunden | Die begrenzte Einrichtungszeit kann abgelaufen sein. Am Display erneut starten |
| Normales Webportal nicht erreichbar | Aktuelle IP unter SETUP prüfen, `http://` verwenden und dasselbe lokale Netzwerk nutzen |
| Portal nach Neustart noch nicht aktuell | Verbindungsanzeige abwarten. Bei einer alten Browserfassung die Seite neu laden |

## Kein Ton oder ein Sender startet nicht

Prüfe zunächst Lautstärke und Lautsprecheranschluss. Die Softwarelautstärke 0 ist stumm. Die Werkseinstellung beträgt 50. Eine Wiedergabe startet nach dem Einschalten erst auf Bedienanforderung.

Teste einen zweiten Sender. Funktioniert dieser, kann die erste Streamadresse veraltet, nicht erreichbar oder ungeeignet sein. Nach einem WLAN- oder Streamabbruch die Wiedergabe erneut starten. Eine Webseite ist nicht automatisch eine direkte Audioadresse.

## SD-Karte, Musik und Cover

| Symptom | Vorgehen |
| --- | --- |
| Karte nicht verfügbar | Wiedergabe beenden, Karte prüfen und erneut einsetzen. FAT32 verwenden |
| Dateien fehlen | Unterstützte Endungen prüfen und große Ordner aufteilen. Der Browser ist auf 128 passende Einträge pro Verzeichnis begrenzt |
| Ordner spielt keine Musik | Die Ordnerwiedergabe nutzt direkte Titel, sie durchsucht keine Unterordner |
| Datei wird angeboten, spielt aber nicht | Kodierung prüfen. Insbesondere Opus wird nicht unterstützt, auch nicht in einer OGG-Datei |
| Cover fehlt | Ein normales JPEG als `folder.jpg` in den Musikordner legen oder hochladen |
| Falscher Uploadordner | Vor dem Hochladen den richtigen Albumordner öffnen und die Zielanzeige prüfen |
| Coverupload abgewiesen | JPEG-Format, Dateigröße bis 1 MB, vorhandenen Ordner und verfügbare Karte prüfen |

## Uhrzeit nach dem Einschalten falsch oder leer

Für den ersten Zeitabgleich ist Internetzugang erforderlich. Picardio verwendet Europe/Berlin. Eine zuvor gültig gesetzte RTC kann die Startzeit liefern. Ohne geeignete Stützbatterie ist der Zeitfortlauf bei vollständig getrennter Versorgung nicht zugesichert. [RTC-Anschluss und Batterieauswahl](Geräte-und-Anschlüsse.md#rtc-und-stützbatterie)

## Hilfe zu einem Fehler anfordern

Nenne Version, Boardrevision, betroffene Funktion und die Schritte zum Nachstellen. Ein Screenshot oder die konkrete Fehlermeldung hilft. Entferne WLAN-Namen, Passwörter, MAC-Adressen und private Netzwerkangaben, bevor Du Bilder oder Protokolle weitergibst.

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Erstinstallation](Picardio-Ersteinrichtung.md) | [Gerät und Anschlüsse](Geräte-und-Anschlüsse.md)
