# Eingebettete AA-Schriften

[Picardio](../../README.md) | [Lizenzen](../../docs/LIZENZEN.md)

Die Firmware verwendet Antonio Medium für LCARS-Beschriftungen und Sender, Noto Sans Regular für kleine Status- und Metadatentexte sowie Dosis SemiBold für die Uhr. Es werden feste Pixelgrößen erzeugt, im Gerät findet keine Schriftskalierung statt. Schriftmetriken werden einmalig geladen, die Glyphen enthalten 8-Bit-Graustufen für Antialiasing.

| Quelldatei | Herkunft | Version und SHA-256 |
|---|---|---|
| `Antonio[wght].ttf` | [Google Fonts, Antonio](https://github.com/google/fonts/tree/95f4904fc8bcf26d3420fe315560c96417c6dec7/ofl/antonio), Commit `95f4904fc8bcf26d3420fe315560c96417c6dec7` | Version 1.002, `9e95a2258ecdf3e45c72c5bbea1c4cd350e8f7bebc87c9dba53b29b1890b8903` |
| `NotoSans-Regular.ttf` | Projekt [Noto Latin Greek Cyrillic](https://github.com/notofonts/latin-greek-cyrillic) laut eingebetteten Metadaten | Version 2.015, `478c558ea716033cd60c03438f628dfa75694dcf6b5f6d505a2f05fd2b4f3823` |
| `Dosis[wght].ttf` | [Dosis, `fonts/variable/Dosis[wght].ttf`](https://github.com/googlefonts/dosis-vf/tree/3407d52f1d1b1c36c14e756ad0b36561d8d44a3b/fonts/variable), Commit `3407d52f1d1b1c36c14e756ad0b36561d8d44a3b` | Version 3.002, `b2238eef0b3464904fed097ef274c704bc63d21407369b7d7a5be7b0821a0e82` |

Alle drei Schriften stehen unter SIL OFL 1.1. Copyright Antonio: The Antonio Project Authors, 2013. Copyright Noto Sans laut Quelldatei: The Noto Project Authors, 2022. Copyright Dosis: The Dosis Project Authors, 2011. Die vollständigen Lizenztexte liegen daneben als `OFL-Antonio.txt`, `OFL-NotoSans.txt` und `OFL-Dosis.txt`. Der Noto-Lizenztext wurde aus dem offiziellen Projekt übernommen, SHA-256 `cee9892f9f0cc8fe882c9e9537ee6a89621d86ee7ceaf70b02e2b2b1c25c061a`. Dosis verwendet die unveränderte `OFL.txt` vom oben genannten Commit, SHA-256 `6dfa3951f0c829518b284608fcc1acb196cba1536b1ae1713a49deccde1ccc53`, ohne erklärte Reserved Font Names. Alle drei Lizenztexte werden vollständig mit Copyright gzip-komprimiert in der Firmware mitgeliefert und sind unter ihren Dateinamen über den lokalen Webserver einschließlich AP erreichbar. Die TTF-Dateien sind unverändert, die Gewichtungsachse von Antonio wird beim Rendern auf 500 gesetzt, die von Dosis auf 600. Auch die daraus erzeugten VLW-Schriftdaten stehen unter OFL 1.1.

Die vorberechneten Schrift- und Symbolressourcen liegen in `src/UiAssets.cpp`. Für den Firmwarebuild ist kein Schriftgenerator nötig. Die Symbole sind eigene einfache Geometrien für Picardio.

[Picardio](../../README.md) | [Lizenzen](../../docs/LIZENZEN.md)
