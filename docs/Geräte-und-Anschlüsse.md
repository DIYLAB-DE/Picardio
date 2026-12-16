# Gerät und Anschlüsse

[Picardio](../README.md) > [Dokumentation](../README.md#dokumentation) > Gerät und Anschlüsse

## Das passende Board

Picardio ist für das **Waveshare ESP32-S3-Touch-LCD-2.8** mit 16 MB Flash in den Boardversionen **V1 mit CST328** und **V2 mit CST3530** eingerichtet. Die genaue Hersteller-SKU lautet **27690**. BerryBase führt das Board als **WS-27690**. Unter diesem [BerryBase-Angebot](https://www.berrybase.de/waveshare-esp32-s3-2.8-display-240x320-5-punkt-touch-wifi-ble-5-dual-core-240-mhz-16mb) wurde das verwendete Gerät bezogen.

**Picardio erkennt die Boardversion beim Start selbst.** Waveshare hat V1 abgekündigt und liefert laut [Hersteller-Wiki](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8) seit dem 5. Juni 2026 V2 aus. Beide verwenden ST7789 als Displaycontroller. V1 besitzt **CST328**, V2 **CST3530** als Touchcontroller. Die Rückseitenkennzeichnung unterscheidet die Revisionen. Die Modelle **ESP32-S3-Touch-LCD-2.8B** und **2.8C** sind andere Boards und für Picardio nicht geeignet.

Ein weiteres Angebot ist [Amazon, ASIN B0D8KKRV5V](https://www.amazon.de/Waveshare-Capacitive-Development-Dual-Core-Processor/dp/B0D8KKRV5V). Welche Boardversion dieses Angebot liefert, ist nicht bestätigt, Picardio läuft auf V1 und V2. Vor einer Bestellung darauf achten, dass es das Modell 2.8 ohne B- oder C-Zusatz ist. Preise und Verfügbarkeit können sich ändern.

## Technische Daten

Die Hardwareangaben stammen aus den verlinkten Herstellerunterlagen. Die Spalte zur Nutzung beschreibt Picardios Funktionsumfang.

| Merkmal | Hardware | Nutzung in Picardio |
| --- | --- | --- |
| Prozessor | ESP32-S3R8, zwei Xtensa-LX7-Kerne, bis 240 MHz | Radio, SD-Musik und Oberfläche |
| Speicher | 16 MB Flash, 8 MB OPI-PSRAM | Voraussetzung für diesen Build |
| Interner Speicher | 512 KB SRAM, 384 KB ROM | System und Dienste |
| Display | 2,8 Zoll IPS, 240 × 320 Pixel, ST7789 | Hochformat, um 180 Grad drehbar |
| Touch V1 | Kapazitiv, CST328, bis fünf Kontakte | Einfingerbedienung und Wischgesten |
| Touch V2 | Kapazitiv, CST3530 | Einfingerbedienung und Wischgesten |
| WLAN | 2,4 GHz, IEEE 802.11 b/g/n | Internetradio, Zeitabgleich und Webportal |
| Bluetooth | BLE 5 in der Hardware | Kein Bluetooth-Audio |
| Audio | PCM5101A-DAC und APA2068-Verstärker | I2S-Ausgabe und digitale Lautstärke |
| Lautsprecher | Herstellerlieferumfang: 2030, 8 Ω, 2 W | Anschluss an die Lautsprecherbuchse |
| Speicherkarte | microSD/TF | FAT32, Musik und Ordnercover |
| Echtzeituhr | PCF85063 | Uhrzeit nach NTP-Abgleich, optional gepuffert |
| Lagesensor | QMI8658, sechs Achsen | Beschleunigungssensor für die Displaydrehung |
| USB | USB-C, native USB-Verbindung | Versorgung, Programmierung und Diagnose |

Der DAC und Verstärker besitzen zwei Audiokanäle. Die Pegelanzeige zeigt zwei Kanäle des Audiosignals. Das ist keine Aussage darüber, wie viele Lautsprecher am jeweiligen Aufbau angeschlossen sind.

## Versorgung und Anschlüsse

Für die Erstinbetriebnahme genügt die Versorgung über ein geeignetes **USB-C-Datenkabel**. Ein reines Ladekabel ermöglicht keine Programmierung. Der USB-Anschluss gehört direkt zum ESP32-S3, ein CH340-Treiber ist für dieses Board nicht die passende Standardlösung.

| Anschluss oder Taste | Zweck |
| --- | --- |
| USB-C | Versorgung und Flashen vom Computer |
| microSD/TF | Musikdateien und `folder.jpg` |
| Lautsprecheranschluss | Anschluss des zum Board passenden Lautsprechers |
| BOOT und RESET | Start des Downloadmodus bei Problemen mit dem Upload |
| Hauptakkuanschluss J1, MX1.25, zweipolig | Laut Hersteller für einen passenden 3,7-V-Lithiumakku mit Ladefunktion |
| RTC-Anschluss J7, SH1.0-2P, 1 mm | Getrennte Stützversorgung der Echtzeituhr |
| I2C-Anschluss | Gemeinsam mit den internen I2C-Komponenten, kein frei austauschbarer GPIO-Anschluss |
| UART und Mehrfachstecker | Weitere vom Hersteller herausgeführte Signale |

Hauptakku und RTC-Stützbatterie haben unterschiedliche Aufgaben und Anschlüsse. Picardio benötigt keinen Hauptakku. Eine Akkuanzeige oder eine Bedienung der gesamten Akkuverwaltung gehört nicht zum Funktionsumfang dieser Fassung. Stecker, Spannungen und Polung vor dem Anschließen anhand des konkreten Boards prüfen.

## RTC und Stützbatterie

**Eine passende wiederaufladbare Stützbatterie kann am Display angeschlossen werden, damit die interne RTC bei getrennter Hauptversorgung weiterläuft.** Vorgesehen ist **J7, SH1.0-2P mit 1 mm Raster**. Im Schaltplan ist **Pin 1 Plus**, **Pin 2 GND**. Die Kabelfarbe allein ist kein verlässlicher Polungsnachweis.

Waveshare nennt ausdrücklich eine wiederaufladbare RTC-Batterie. Der [Schaltplan](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8/ESP32-S3-Touch-LCD-2.8.pdf) verbindet den Anschluss über eine Schottky-Diode mit 3,3 V. Im RTC-Zweig ist kein eigener Laderegler oder Serienwiderstand eingezeichnet. Deshalb ist eine gewöhnliche, nicht wiederaufladbare **CR2032 keine geeignete direkte Empfehlung**.

Die Herstellerunterlagen legen keinen eindeutigen Akkutyp für diesen Anschluss fest. Vor der Auswahl muss Waveshare einen zur Beschaltung passenden Typ bestätigen oder die Beschaltung am konkreten Board fachgerecht geprüft werden. Ein bestimmter Akku und der Zeitfortlauf nach vollständiger Versorgungstrennung sind für Picardio noch nicht bestätigt. Der 3,7-V-Hauptakku gehört an J1 und ersetzt diese Klärung nicht.

## Verwendete Signale

Diese Belegung gilt für beide Boardversionen. Es müssen für den normalen Betrieb keine dieser internen Verbindungen umverdrahtet werden.

| Funktion | GPIOs |
| --- | --- |
| Display SPI | MOSI 45, Takt 40, CS 42, DC 41, Reset 39, Hintergrundlicht 5 |
| Touch | SDA 1, SCL 3, Reset 2, Interrupt 4 |
| RTC und Lagesensor | SDA 11, SCL 10 |
| I2S-Audio | Daten 47, BCLK 48, WS 38 |
| SD im 1-Bit-Modus | Takt 14, CMD 17, D0 16, D3 21 vor Initialisierung auf High |

## Originalunterlagen

- [Waveshare-Wiki mit Revisionshinweisen und Komponentenübersicht](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8)
- [Herstellerressourcen mit V1- und V2-Beispielen](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2.8/Resources-And-Documents)
- [Schaltplan als PDF](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8/ESP32-S3-Touch-LCD-2.8.pdf)
- [Mechanische Zeichnung als PDF](https://files.waveshare.com/wiki/ESP32-S3-Touch-LCD-2.8/ESP32-S3-Touch-LCD-2.8_structure.pdf)

[Picardio](../README.md) | [Dokumentation](../README.md#dokumentation) | [Erstinstallation](Picardio-Ersteinrichtung.md) | [Fehlerhilfe](Fehlerhilfe.md)
