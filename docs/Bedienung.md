# Bedienung

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Bedienung

## Orientierung auf dem Display

Die linke Leiste führt zum Hauptscreen, zum Radio, zum SD-Player und zu **SETUP**. Die Lautstärke steht oben rechts. Ein Tipp auf diese Anzeige öffnet ebenfalls die Einstellungen. Ein Wechsel der Ansicht beendet die Wiedergabe nicht.

| Hauptscreen | Einstellungen | English |
| --- | --- | --- |
| [![Hauptscreen](bilder/bedienung/hauptscreen.png)](bilder/bedienung/hauptscreen.png) | [![Einstellungen](bilder/bedienung/einstellungen.png)](bilder/bedienung/einstellungen.png) | [![Englische Einstellungen](bilder/bedienung/einstellungen-en.png)](bilder/bedienung/einstellungen-en.png) |

## Hauptscreen und Uhr

Der Hauptscreen zeigt Uhrzeit und Datum sowie die aktuelle Quelle. Während Radio oder SD-Musik läuft, erscheinen die zugehörigen Informationen im unteren Bereich. Ohne gültige Zeit wartet die Anzeige auf die Zeitsynchronisation.

Picardio holt die Zeit über das Internet. Die Anzeige verwendet **Europe/Berlin** mit automatischer Sommer- und Winterzeit. Nach einem erfolgreichen Abgleich wird auch die eingebaute RTC gestellt. Eine gültige RTC-Zeit kann beim Start ohne Internet übernommen werden. Damit die Uhr bei vollständig getrennter Versorgung weiterläuft, kann eine passende [RTC-Stützbatterie](Geräte-und-Anschlüsse.md#rtc-und-stützbatterie) angeschlossen werden.

| Radio auf dem Hauptscreen | SD-Musik auf dem Hauptscreen |
| --- | --- |
| [![Hauptscreen mit Radio](bilder/bedienung/hauptscreen-radio.png)](bilder/bedienung/hauptscreen-radio.png) | [![Hauptscreen mit SD-Musik](bilder/bedienung/hauptscreen-sd.png)](bilder/bedienung/hauptscreen-sd.png) |

## Lautstärke und Sprache

Unter **SETUP** ändern Minus und Plus die Lautstärke von 0 bis 100. **0** bedeutet stumm. Bei der Erstinstallation ohne gespeicherten Wert gilt **50**. Ein normaler Neustart oder ein Update erhält einen gültig gespeicherten Wert.

Mit **Deutsch** und **English** wechselst Du die Sprache für Gerät und Webportal gemeinsam. Die Auswahl wird gespeichert. Eine fehlgeschlagene Speicherung wird angezeigt. Warte auf die bestätigte Anzeige, bevor Du das Gerät ausschaltest. Die Displayhelligkeit stellst Du im [Webportal unter SETUP](Weboberfläche.md#setup) ein.

## Drehung

Picardio erkennt die beiden Hochformatlagen und dreht Darstellung und Bedienung automatisch um 180 Grad. Querformat gehört nicht zu den unterstützten Ansichten. Während einer Berührung wird die Orientierung beibehalten.

## WLAN einrichten

Ohne gespeichertes WLAN-Profil startet die Einrichtung automatisch. Später öffnest Du **SETUP**, tippst auf das WLAN-Feld und anschließend auf **Einrichtung starten**. Eine laufende Radiowiedergabe wird für die Einrichtung beendet. SD-Musik kann weiterlaufen.

| Vor dem Start | Aktive Einrichtung |
| --- | --- |
| [![WLAN-Einrichtung starten](bilder/bedienung/wlan-start.png)](bilder/bedienung/wlan-start.png) | [![Aktive WLAN-Einrichtung](bilder/bedienung/wlan-aktiv.png)](bilder/bedienung/wlan-aktiv.png) |

Netzwerkname, Schlüssel und MAC-Adresse sind in den Aufnahmen abgedeckt. Auf Deinem Display stehen die tatsächlichen Werte.

1. Verbinde Handy oder Computer mit dem angezeigten WLAN und dessen Schlüssel.
2. Öffne **http://192.168.4.1** im Browser. Bleibe für die Einrichtung mit diesem WLAN verbunden, auch wenn das Betriebssystem eine fehlende Internetverbindung meldet.
3. Wähle Dein 2,4-GHz-WLAN aus der Liste oder gib den Namen manuell ein. Trage das WLAN-Passwort ein und bestätige die Verbindung.
4. Picardio prüft die Verbindung. Erst eine erfolgreiche Verbindung wird als neues Profil gespeichert. Danach startet das Gerät neu.
5. Verbinde Handy oder Computer wieder mit Deinem normalen WLAN. Die Geräteadresse findest Du anschließend im WLAN-Feld unter **SETUP**.

Der Einrichtungszugang ist auf zehn Minuten begrenzt. Die verbleibende Zeit steht auf dem Display. Mit **Einrichtung beenden** kannst Du sie schließen. Ein vorhandenes Profil bleibt bei einem fehlgeschlagenen Verbindungsversuch erhalten.

Während der Einrichtung steht der WLAN-Schlüssel auf dem Display. Deshalb ist die normale Bildschirmaufnahme dieser Ansicht gesperrt.

## Einschalten und Ausschalten

Nach dem Start erklingt die Begrüßung in der eingestellten Sprache, sofern die Startsound-Dateien installiert sind. Radio und SD-Musik starten erst auf Deine Anforderung. Vor dem Entfernen einer SD-Karte die Wiedergabe beenden und einen laufenden Coverupload abschließen.

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Radio und Musik](Radio-und-Musik.md) | [Weboberfläche](Weboberfläche.md)
