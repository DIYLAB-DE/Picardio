# Weboberfläche

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Weboberfläche

## Verbinden

Verbinde Deinen Computer oder Dein Handy mit demselben Netzwerk wie Picardio. Die lokale IP-Adresse steht am Display unter **SETUP** im WLAN-Feld. Gib sie mit `http://` in die Browseradresszeile ein. Die Einrichtung eines neuen WLAN-Profils erfolgt über den getrennten [Einrichtungszugang](Bedienung.md#wlan-einrichten).

Das Portal besitzt keine separate Anmeldung. Es ist für ein vertrauenswürdiges lokales Netzwerk vorgesehen. Eine Portweiterleitung aus dem Internet sollte nicht eingerichtet werden. Das obere Statusfeld zeigt, ob die Verbindung zu Picardio besteht.

## Radio

**RADIO** zeigt den laufenden oder ausgewählten Sender, Metadaten, Wiedergabetasten und Lautstärke. Rechts steht die Senderliste, auf schmalen Bildschirmen folgt sie darunter. Ein Klick auf einen Sender startet ihn. Die Sterne ändern den Favoritenstatus. **Alle Sender**, **Favoriten** und das Suchfeld grenzen die Liste ein.

| Desktop | Handy |
| --- | --- |
| [![Radio im Webportal](bilder/web/radio-klein.jpg)](bilder/web/radio.jpg) | [![Radio auf schmalem Bildschirm](bilder/web/radio-mobil-klein.jpg)](bilder/web/radio-mobil.jpg) |

## Sender bearbeiten

**Bearbeiten** öffnet den Editor des betreffenden Platzes. Kurzname, vollständiger Name und Stream-URL haben getrennte Felder. Die Anzeige unter jedem Feld zählt die belegten UTF-8-Bytes. Umlaute können mehrere Bytes belegen. Zulässig sind 23 Bytes für den Kurznamen, 63 für den Namen und 255 für die URL.

Die Streamadresse muss mit `http://` oder `https://` beginnen. Eine normale Webseite des Senders ist häufig keine direkt abspielbare Streamadresse. Die Eingabeprüfung testet die URL nicht als Audiostream.

**Speichern** überträgt den Entwurf, **Abbrechen** verwirft ihn. Eine laufende Wiedergabe wird durch das Bearbeiten nicht unterbrochen. Eine geänderte Streamadresse wird beim nächsten Start dieses Senders verwendet. Falls die Liste zwischenzeitlich an anderer Stelle geändert wurde, lade den aktuellen Stand neu, bevor Du weiter bearbeitest.

[![Sendereditor](bilder/web/sendereditor-klein.jpg)](bilder/web/sendereditor.jpg)

## Sender sortieren

Unter **Sortieren** erscheint eine Vorschau aller 70 Plätze, auch der leeren. Wähle den bisherigen Platz und die Zielposition. **Verschieben** ändert zunächst nur den Entwurf. Erst **Speichern** übernimmt die gesamte neue Reihenfolge. Mit **Abbrechen** bleibt die gespeicherte Liste unverändert.

[![Senderliste sortieren](bilder/web/sortieren-klein.jpg)](bilder/web/sortieren.jpg)

## Senderliste sichern und importieren

**Exportieren** lädt die vollständige Liste als JSON-Datei herunter. Sichere diese Datei vor größeren Änderungen und Updates.

**Importieren** öffnet die Dateiauswahl. Nach Auswahl einer passenden JSON-Datei erscheint dieselbe Listenvorschau mit einer Zusammenfassung. Prüfe die Einträge und Hinweise. Erst **Speichern** ersetzt die vorhandene Liste. **Abbrechen** übernimmt nichts. Verwende das von Picardio exportierte Format mit allen 70 Plätzen.

Eine Datei mit ungültigem Aufbau wird mit einer Fehlermeldung abgewiesen. Namen, URLs und Favoriten sind Teil der Liste, WLAN-Passwörter werden darüber nicht exportiert.

[![Importvorschau](bilder/web/import-klein.jpg)](bilder/web/import.jpg)

## SD-Player

**SD** öffnet den SD-Player. Er bietet Wiedergabe, Pause, Stopp, Titelwechsel, die Wiederholungsmodi **Aus**, **Titel** und **Alle** sowie die Zufallswiedergabe mit **Aus** und **Ein**. Der Dateibereich zeigt den aktuellen Ordner. Ein Ordner lässt sich öffnen oder über seine gesonderte Wiedergabetaste als Folge starten. Die Zurücktaste führt zum Elternordner. **Neu einlesen** aktualisiert den Ordnerinhalt.

| SD-Musik und Dateibrowser | Handy |
| --- | --- |
| [![SD-Webansicht](bilder/web/sd-klein.jpg)](bilder/web/sd.jpg) | [![SD-Webansicht mobil](bilder/web/sd-mobil-klein.jpg)](bilder/web/sd-mobil.jpg) |

## Cover hochladen

Öffne zunächst den gewünschten Albumordner. Unter **Albumcover hochladen** steht der Zielordner. Wähle mit **JPEG auswählen** ein JPEG bis 1 MB und prüfe den angezeigten Dateinamen. **Cover hochladen** speichert oder ersetzt `folder.jpg` in diesem Ordner. Die Fortschrittsanzeige und die abschließende Meldung zeigen den Verlauf.

Während eines Uploads steht **Abbrechen** zur Verfügung. Entferne die Karte nicht während des Schreibens. Musikdateien selbst werden am Computer auf die Karte kopiert, der Uploadbereich dient ausschließlich dem Ordnercover.

## SETUP

**SETUP** enthält Sprache, Lautstärke und Displayhelligkeit. Die Sprache gilt gleichzeitig am Gerät. Mit dem Helligkeitsregler wählst Du einen Wert von 5 bis 100 Prozent. Erst **Speichern** übernimmt ihn. Die bestätigte Helligkeit wird getrennt angezeigt, damit ein noch nicht gespeicherter Entwurf erkennbar bleibt.

| Einstellungen | Handy |
| --- | --- |
| [![Webeinstellungen](bilder/web/setup-klein.jpg)](bilder/web/setup.jpg) | [![Webeinstellungen mobil](bilder/web/setup-mobil-klein.jpg)](bilder/web/setup-mobil.jpg) |

Unter **Bildschirmaufnahme** kannst Du den aktuellen Gerätebildschirm als PNG herunterladen. Die Aufnahme hat die native Auflösung von 240 × 320 Pixeln. Die aktive WLAN-Einrichtungsansicht ist zum Schutz ihres angezeigten Schlüssels gesperrt. Prüfe sonstige Netzwerkangaben vor dem Weitergeben eigener Screenshots.

## WLAN-Einrichtungsportal

Dieses Portal erscheint nur im am Display gestarteten Einrichtungsnetz. Öffne dort **http://192.168.4.1**. Es zeigt gefundene WLANs sowie Felder für Netzwerkname und Passwort. Du kannst einen gelisteten Namen übernehmen oder ihn manuell eingeben. Das Passwort wird verdeckt eingegeben. Nach erfolgreicher Verbindungsprüfung speichert Picardio das Profil und startet neu.

[![WLAN-Einrichtungsportal mit abgedeckten Netzwerknamen](bilder/web/wlan-klein.jpg)](bilder/web/wlan.jpg)

Die Aufnahme zeigt das echte Einrichtungsportal. Private Netzwerknamen sind abgedeckt. Weitere Schritte stehen unter [WLAN einrichten](Bedienung.md#wlan-einrichten).

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Radio und Musik](Radio-und-Musik.md) | [Fehlerhilfe](Fehlerhilfe.md)
