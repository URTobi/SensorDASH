# SDProbe (optional)

Den Ordner **tools/SDProbe** als eigenes PlatformIO-Projekt oeffnen.
Nur verwenden, wenn SensorDASH weiterhin einen Mount-Fehler anzeigt.

- Karte bei ausgeschaltetem ESP32 einlegen.
- Testprojekt flashen, seriellen Monitor auf 115200 Baud oeffnen, RESET.
- Die komplette Ausgabe (insbesondere ESP-IDF-/SD_MMC-Fehlercodes) kopieren.
- Das Display bleibt bewusst unbenutzt. Die Karte wird nur eingebunden
  und Kartentyp/Groesse gelesen. Keine Datei wird geoeffnet oder geaendert,
  keine automatische Formatierung.
- Anschliessend das normale SensorDASH_HistoryCursor-Projekt wieder flashen.

Falls beide Modi auch ohne Display und Logging scheitern, das Dateisystem
am PC pruefen (zuerst Dateien sichern!) und moeglichst eine bekannte
funktionierende FAT32-microSD separat testen.
