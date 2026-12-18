# SensorDASH – Stufe 10: Historiencursor / Safely Eject / feste 1 Hz

Basis ist Stufe 9 (SensorDASH_SafeEject) mit ES3C40P,
ST7796S, FT6336U und BME280. Weiterhin PlatformIO, Arduino-ESP32,
LovyanGFX 1.3.1 und Adafruit BME280 2.3.0. SD_MMC und Preferences (NVS)
stammen aus dem Arduino-Framework. Keine weitere externe Bibliothek.

## Messung und Anzeige

- Querformat 480 x 320, schwarzer Hintergrund. Ein neuer horizontaler
  Pixel je Sekunde, 480 Sekunden (8 Minuten) Live-Zeitfenster.
- Der BME280 arbeitet im Forced Mode: der feste 1-Hz-Scheduler
  loest je eine neue Messung aus und wartet auf ihren Abschluss. Der interne IIR-Filter
  ist ausgeschaltet, damit die Sensorwerte schneller auf Aenderungen reagieren.
- Graphen, Kopfzeile und SD-Log verwenden exakt denselben Messdatensatz.
  Temperatur, rH und Druck werden mit einer Nachkommastelle angezeigt.
  Alle drei werden gemeinsam mit 1 Hz aktualisiert. Kopfzeile und Log bleiben Rohwerte.
  Messwerte koennen bei unveraenderten Bedingungen natuerlich gleich bleiben.
- Messwerte im Log bleiben float32-Rohwerte, nicht gerundete Anzeigenwerte.
- Mapping: Minimum unten (Pixel 1), Maximum oben (Pixel 320).
  Standardwerte: Temperatur 0..31,9 C; rH 10..90 %; Druck 930..1000 hPa
  absolut lokal. In View > Map fuer jeden Graphen frei aenderbar.
  Werte ausserhalb des Bereichs werden nur bei der Darstellung geclippt.
  Der Live-Ringpuffer enthaelt Rohmesswerte, keine Pixelkoordinaten.
  Mapping- und Farbaenderungen wirken daher sofort auf alle vorhandenen
  Live- und Historienwerte, ohne den Puffer zu loeschen.
- Ungueltige Messungen: "--" in der Kopfzeile und Luecken im Graphen.
  Verpasste Sekunden werden nicht durch erfundene Messungen aufgefuellt.
  Das feste 1-Hz-Messraster ist das Ziel; ein Sensor-Timeout oder andere Hardwarefehler
  koennen zu Luecken fuehren. Keine harte Echtzeitgarantie.

## Bedienung

Einmal tippen: **View**, **Log** und **Settings** erscheinen. Beim zweiten
Tippen auf einen der Buttons oeffnet sich die jeweilige Ansicht.
Ohne Beruehrung verschwinden die Buttons im Graph nach 5 s; in einem
geoeffneten Menue erfolgt keine automatische Rueckkehr.

- **View:** Tippe auf die Zeile oder AN/AUS, um den jeweiligen Graph
  ein- oder auszublenden. Mit "Farbe" oeffnest du eine Palette von 16
  Farben. Tippe ein Farbfeld an und bestaetige mit Save; Cancel verwirft
  die Farbauswahl. Kopfzeile und Kurve verwenden jetzt exakt denselben
  RGB565-Farbwert, auch bei reinem Blau. Es gibt keine automatische
  Aufhellung mehr.
  Alle Sensorwerte werden auch bei ausgeblendetem Graph weiterhin gemessen,
  im Ringpuffer aufgenommen und geloggt.
- **Log:** Direkt erreichbar. Zeigt SD-Status, Anzahl ausstehender RAM-
  Datensaetze, gespeicherte und verworfene Records. Waehle 1 h, 4 h, 12 h,
  24 h oder 7 Tage fuer eine historische Momentaufnahme. "Speichern"
  stoesst eine sofortige SD-Schreibung an. **Safely Eject** beendet die
  SD-Aufzeichnung kontrolliert; siehe Anleitung unten. Die Live-Anzeige laeuft
  auch nach dem Auswurf bei 1 Hz weiter.
- **View > Map:** Jede Graphzeile besitzt jetzt neben AN/AUS und Farbe
  einen eigenen Map-Button. Er oeffnet nur den Mapping-Editor dieses Kanals
  (Temperatur C, Luftfeuchte % oder Luftdruck hPa).
  Tippe auf einen Min- oder Max-Wert, um die numerische
  Touch-Tastatur zu oeffnen. Die erste Ziffer ersetzt den bisherigen Wert.
  DEL loescht das letzte Zeichen, CLR das ganze Feld, +/- wechselt das
  Vorzeichen, der Punkt ist das Dezimaltrennzeichen. Mit OK uebernimmst
  du die Eingabe in den Entwurf; Cancel verwirft die einzelne Eingabe.
  Mit Save speicherst du die beiden Werte des ausgewaehlten Kanals. Minimum muss kleiner als
  Maximum sein; nicht endliche oder ungeeignete Werte werden abgelehnt.
  Zurueck verwirft nicht gespeicherte Entwuerfe. Save bzw. Zurueck fuehren zu View.
- **Settings:** Zwei Unterbuttons nebeneinander: Time und Smooth.
- **Settings > Time:** Tag, Monat, Jahr (2000 bis 2099), Stunde, Minute und
  Sekunde antippen und ueber die numerische Tastatur einstellen. Save
  stellt Datum und Uhrzeit. Die aktuell laufende Zeit steht oben im
  Time-Menue. Die Eingabefelder bleiben bis Save bzw. Zurueck ein Entwurf.
  Gueltige Schaltjahre und Monatslaengen werden geprueft, ungueltige Werte
  (z.B. 31. Februar) nicht uebernommen. Vor dem ersten Stellen zeigt das
  Menue "Uhr nicht gesetzt"; das Builddatum dient nur als Eingabevorschlag.
  Nach Reset/Neustart Uhr erneut einstellen. Es gibt keine automatische
  Zeitzone, Sommerzeitumstellung, NTP-Synchronisierung oder externe RTC.
- **Settings > Smooth:** Fuer jeden Graphen separat einen gleitenden
  Mittelwert auswaehlen: Aus (1), 3, 5 oder 10 Messwerte. Save uebernimmt
  die Auswahl. Standard: Temperatur Aus, Luftfeuchte Aus, Luftdruck 5.
  Die Glattung wird ausschliesslich beim Zeichnen aus den im Ringpuffer
  vorhandenen Rohwerten berechnet. Sie ueberbrueckt keine ungueltigen
  Messwerte. Neue Einstellungen wirken sofort auf den vorhandenen Graph,
  ohne den Puffer zu loeschen. Kopfzeile und SD-Rohdaten bleiben unveraendert.
  In der Historie erfolgt die Glattung ueber die dargestellten
  Spaltenmittelwerte. Bei aktivem Smooth werden rohe Min/Max-Spitzenstriche
  ausgeblendet; bei Aus ist die unveraenderte Min/Max-Darstellung wieder da.
- **Historie:** Graphen nutzen dieselben einstellbaren Farben,
  Sichtbarkeiten und vertikalen Bereiche wie im Live-Modus; pro horizontaler
  Spalte wird ein Zeitintervall aggregiert. Linien zeigen den Mittelwert,
  vertikale Striche Min/Max. So bleiben auch Spitzen erhalten.
  Bei kurzer Vorgeschichte bleiben aeltere Bereiche leer. Die Kopfzeile
  zeigt weiter LIVE-Messwerte (in der Historie gekennzeichnet).
  Finger ca. 350 ms auf den Graph halten: senkrechter Cursor und
  zweite Kopfzeile mit den drei historischen Rohwerten. Finger nach links
  oder rechts ziehen, um die Stelle zu wechseln. Beim Loslassen
  verschwinden Cursor und zweite Zeile. Kurzer Tap blendet weiterhin
  dieselben drei Buttons ein; sichtbare Buttons sind sofort antippbar. Ueber Log > Live gelangst
  du zur Liveansicht zurueck. Zum Aktualisieren eines Snapshots erneut
  den Zeitraum waehlen. Abtastung und Aufzeichnung laufen weiter, solange
  kein SD-Auswurf angefordert wurde.

### Historiencursor: Messwert zu einem Zeitpunkt

1. Im Log-Menue einen Zeitraum auswaehlen und warten, bis der Graph geladen ist.
2. Finger an die gewuenschte X-Position setzen und mindestens 350 ms halten.
3. Der Cursor zeigt die ausgewaehlte Spalte. Die obere Zeile bleibt LIVE,
   darunter erscheinen Temperatur, rH und Druck des tatsaechlich gespeicherten
   Messdatensatzes in den eingestellten Farben (je eine Nachkommastelle).
   Auch ausgeblendete Graphen haben weiterhin historische Zahlenwerte.
4. Eine kleine Beschriftung nennt das aufgezeichnete Datum und die Uhrzeit.
   Ohne gestellte Uhr wird stattdessen der Abstand in Betriebszeit zum
   Ende der geladenen Momentaufnahme angezeigt. Das ist keine reale
   Zeitangabe bei ausgeschaltetem Geraet.
5. Horizontal ziehen, um andere Stellen auszuwaehlen. Loslassen blendet
   die zweite Zeile und den Cursor wieder aus.

Die Historie verdichtet einen Zeitraum auf 480 sichtbare Spalten. Je Spalte
wird zusaetzlich zum Min/Max/Mittelwert der echte CRC-gueltige Datensatz
gespeichert, dessen Messzeit am naechsten zur Spaltenmitte liegt.
Bei gleichem Abstand gewinnt der aeltere Datensatz. Alle drei angezeigten
Rohwerte stammen aus demselben Record; es gibt keine Interpolation und
keine Glattung der Cursor-Zahlen. Deshalb koennen die Werte von der
geglaetteten bzw. gemittelten Graphlinie abweichen. Fehlende Messwerte
erscheinen als --. Leere Spalten werden nicht mit Nachbarwerten aufgefuellt.

| Historienfenster | Zeit pro horizontalem Pixel |
|---|---|
| 1 h | ca. 7,5 s |
| 4 h | 30 s |
| 12 h | 90 s |
| 24 h | 3 min |
| 7 Tage | 21 min |

Der Cursor verwendet ausschliesslich den bereits geladenen RAM-Snapshot.
Es gibt keine zusaetzlichen SD-Zugriffe beim Halten oder Verschieben.
Der zusaetzliche Speicher (ca. 15 KiB) wird erst bei der ersten
Historienabfrage bevorzugt im PSRAM reserviert, also nicht vor dem
SD-Mount. Wenn kein genuegender Speicher vorhanden ist, bleibt der
Graph verfuegbar und beim Halten erscheint "Cursor-RAM fehlt".
Das binaere Logformat und der CSV-Export sind unveraendert.

### Festes Messraster und Darstellungsglattung

| Smooth | Gleitendes Fenster im Live-Graph |
|---|---|
| Aus | Rohwert |
| 3 | laufender Wert und bis zu 2 vorherige |
| 5 | laufender Wert und bis zu 4 vorherige |
| 10 | laufender Wert und bis zu 9 vorherige |

Bei 1 Hz entsprechen die Fenster ungefaehr 3, 5 und 10 Sekunden.
Groessere Fenster glaetten staerker, verzoegern aber sichtbare Aenderungen.
Die Live-Breite bleibt 8 Minuten. Die vorherige einstellbare Frequenz
wurde vollstaendig entfernt; alte NVS-Frequenzwerte werden nicht geladen.
Uhrzeit und CSV behalten das v3-Format mit Millisekunden. Vorhandene
Aufzeichnungen mit hoeherer Frequenz sind weiterhin lesbar.

### Einstellungen dauerhaft speichern

Mapping, Farbe, Sichtbarkeit und Smooth werden in einem versionierten NVS-Datensatz
im Flash des ESP32 gespeichert, unabhaengig von der SD-Karte. Es wird nur
nach bewussten Aenderungen geschrieben, nicht pro Messung. Nach Neustart
werden die Werte geladen; bei fehlendem oder ungueltigem Datensatz gelten
die Standardwerte. Der neue NVS-Datensatz `graphs-v2` laedt beim Update
vorhandene Werte aus `graphs-v1` mit den neuen Smooth-Standardwerten.
Der alte Datensatz wird nicht ueberschrieben.
"NVS-Fehler" bedeutet, dass aktuelle Aenderungen nur
im RAM vorliegen. Eine erneute Save-Bestaetigung versucht die Speicherung
noch einmal. Die vorhandene SD-Datei wird durch Einstellungen nicht veraendert.

### Touch

FT6336U 0x38 und BME280 (0x76/0x77) teilen GPIO16/15 bei 100 kHz. Das Modul
liest jetzt TD_STATUS und die ersten X/Y-Registers aus. Fuer die
Querformatrotation 1 wird Portrait (rawX,rawY) standardmaessig zu
(rawY,319-rawX). Der serielle Monitor gibt Roh- und Bildschirmkoordinaten aus.
Wenn die Buttons an falschen Stellen reagieren (Digitizer-Einbaulage),
in `include/AppConfig.h` die passenden `TouchFlipX`, `TouchFlipY` bzw.
`TouchRawSwapXY` anpassen. Default: false bei allen drei. Die Transformation
ist auf dem PC getestet, die tatsaechliche Touch-Ausrichtung muss am Board
geprueft werden. TouchInput liefert Down, Held, Up und bei anhaltendem
I2C-Lesefehler Cancel. Menuebuttons reagieren weiterhin nur einmal
pro Tap, auch bei langem Halten.

## SD-Start und Diagnose

Wenn im vorherigen Stand "SD nicht verfuegbar" erschien, schlug bereits
SD_MMC.setPins(), SD_MMC.begin() oder die Kartenerkennung fehl. Die Logdatei
war zu diesem Zeitpunkt noch gar nicht geoeffnet. Die konkrete Ursache
laesst sich ohne die Ausgabe des echten Boards nicht sicher bestimmen.

- SD-Mount findet jetzt direkt nach Serial.begin() statt, VOR LCD/Sprite,
  I2C und Sensorinitialisierung. Der grosse Schreibpuffer wird erst nach
  erfolgreichem Mount im DMA-faehigen internen RAM reserviert.
- Bei festen 1 Hz wurden Log-Puffer, Lesechunk und Queue weiter reduziert.
  Bei zu wenig Speicher wird automatisch ein 60-Record- statt 120-Record-Puffer
  und eine kleinere Queue verwendet, ohne das Messraster zu aendern.
- Zuerst wird die bisherige 4-Bit-Pinbelegung versucht. Falls das fehlschlaegt,
  wird mit 1 Bit (CLK/CMD/D0) erneut versucht. Keine Aenderung der realen Pins,
  kein automatisches Formatieren. Die Anzeige nennt den Modus bei Erfolg.
- Bestehende Dateien /sensordash-v1.bin, /sensordash-v2.bin und
  /sensordash-v3.bin bleiben im bekannten Format. Keine Migration noetig.
- Ist die Initialisierung nicht erfolgreich, laeuft die Liveanzeige weiter.
  Ohne vorherigen erfolgreichen Safely-Eject-Auswurf darf die Karte nicht
  im Betrieb entnommen werden. Neu einbinden nur durch Neustart.

### Statusmeldungen unter Log

| Meldung | Bedeutung |
|---|---|
| SD bereit (4 Bit) / SD bereit (1 Bit) | Mount und Worker erfolgreich |
| SD Pin-Konfiguration fehlgeschlagen | Pin-Konfiguration des SD-Controllers gescheitert |
| SD Mount fehlgeschlagen (4/1 Bit) | Kein erfolgreicher Mount, Karte/Kontakt/Dateisystem bzw. SD-Treiber pruefen |
| SD Karte nicht erkannt | Controller gestartet, aber keine Karte erkannt |
| SD Logdatei nicht lesbar | Karte eingebunden, aber aktuelles v3-Log konnte nicht geoeffnet/geprueft werden |
| SD RAM zu klein | Auch der reduzierte Puffer oder die Queue konnten nicht angelegt werden |
| SD Worker-Start fehlgeschlagen | SD-Task konnte auch mit kleinem Puffer nicht gestartet werden |
| SD Schreibfehler (Retry) | Laufender Worker versucht nach Fehler erneut zu schreiben |
| SD wird freigegeben - NICHT entnehmen | Aufzeichnung angehalten; ausstehende Daten werden geschrieben |
| Auswurf fehlgeschlagen - NICHT entnehmen | Noch keine Freigabe; RAM-Daten bleiben erhalten; Retry Eject antippen |
| SD kann entnommen werden / Log pausiert | Daten bestaetigt, Dateideskriptoren geschlossen, SD-Treiber abgemeldet |

### Test auf dem ESP32

1. ESP32 ausschalten, bestehende SD-Karte korrekt einstecken; nicht formatieren
   und nicht im laufenden Betrieb entfernen.
2. Neues Projekt `SensorDASH_HistoryCursor` in PlatformIO oeffnen, kompilieren und flashen.
3. Seriellen Monitor mit 115200 Baud oeffnen und RESET druecken.
4. Im Log-Menue muss bei Erfolg "SD bereit (4 Bit)" oder "SD bereit (1 Bit)"
   erscheinen. Nach einigen Messungen "Puffer" beobachten, dann "Speichern"
   druecken. "Gespeichert" muss zunehmen und "Puffer" abnehmen (neue Samples
   koennen inzwischen einlaufen).
5. Falls es weiterhin nicht funktioniert, die ersten SD-Zeilen aus dem
   seriellen Monitor inklusive RAM-Werten und beiden Mount-Versuchen
   weitergeben. Der Ordner `tools/SDProbe` ist ein eigenstaendiges
   Minimalprojekt, mit dem sich der SD-Mount ohne Display, Logger oder
   Sensor pruefen laesst. Vor einer Dateisystemreparatur oder Formatierung die
   vorhandenen Dateien am PC sichern; eine bekannte funktionierende FAT32-
   Karte kann separat getestet werden.

## SD-Logging

- Integrierte microSD, SDMMC 4 Bit mit 1-Bit-Fallback. GPIO: CLK 38, CMD 40, D0 39, D1 41,
  D2 48, D3 47. Die Firmware formatiert keine Karte automatisch.
  Karte vor Inbetriebnahme einlegen, FAT32 empfohlen. Ohne Karte funktioniert
  das Display weiterhin; nach dem Einlegen neu starten.
- Jede Messung (einmal pro Sekunde) wird in eine FreeRTOS-Queue gelegt.
  Die SD-Datei wird von einem separaten Task auf Core 0 verarbeitet.
  Die Arduino-Loop (normalerweise Core 1) wartet NICHT auf die Schreibvorgaenge.
  Alle SD-Operationen inklusive History-Reads werden durch diesen einen
  Worker serialisiert. Es kann trotzdem hardwarebedingte Latenzen geben.
- Standard: **max. 120 Records / ca. 2 Minuten**, gepuffert.
  Bei 1 Hz sind das ca. 120 Records (3.840 Byte).
  Speicherfreigabe erst nach erfolgreichem POSIX-Write, fsync und close
  sowie byteweiser Ruecklesepruefung des gesamten geschriebenen Blocks.
  Alle Rueckgabewerte der Schreib- und Synchronisierungsfunktionen werden
  geprueft. Zeitlimit sichert auch Teilbloecke. Bei RAM-Fallback passen 60 Records in den Schreibpuffer; dann wird ca. jede Minute geschrieben.
  In `AppConfig.h` sind `LogBatchRecords` und `LogFlushIntervalMs` einstellbar.
  Bei manueller "Speichern"-Aktion und beim History-Snapshot kann auch vorzeitig
  geschrieben werden. Eine 128-Record-Zwischenqueue (RAM-Fallback: 64) faengt kurze SD-Stalls ab.
- Neue Records werden in `/sensordash-v3.bin` geschrieben und bei Neustart
  fortgesetzt. Die alten `/sensordash-v1.bin` und `/sensordash-v2.bin`
  werden nicht veraendert. Gueltige, nicht ueberlappende Altlogs derselben
  Aufzeichnung werden in der Historie weiterhin beruecksichtigt.
  CRC32 pro Record prueft Datenintegritaet. Unvollstaendige bzw. CRC-ungueltige
  letzte Records (bis 128) werden beim Neustart durch neue Records ab dem
  letzten gueltigen Offset ersetzt. Bei unbekannter/beschaedigter ganzer Datei
  oder schwerwiegender Korruption: nicht automatisch ueberschreiben.
- Bei Fehlern bleibt der nicht bestaetigte Block im RAM. Nach 30 s
  wird derselbe Datei-Offset erneut beschrieben; dadurch kein doppeltes
  Anhaengen nach einem kurzen Fehler. Ist die Queue voll, werden neue
  Records verworfen und gezaehlt. SD-Hotplug/erneuter Mount ohne Neustart wird nicht unterstuetzt.
- Bei Stromausfall koennen unter Normalbedingungen bis ca. 2 Minuten
  noch nicht gespeicherte Werte verloren gehen; bei SD-Fehlern/Rueckstau mehr.
  CRC und Ruecklesepruefung ersetzen kein Dateisystem-Journal.
  Vor Entnahme oder geplantem Ausschalten: "Safely Eject" im Log-Menue
  ausfuehren und die erfolgreiche Freigabe abwarten.
- Keine automatische Loescheinstellung; der laengste darstellbare Zeitraum
  betraegt 7 Tage, die Datei kann laenger wachsen. Es gilt die kleinere
  Grenze von FAT32 (knapp 4 GiB) und dem POSIX-Dateioffset (off_t; bei
  32 Bit knapp 2 GiB). Rechtzeitig archivieren. Datenbedarf neuer v3-Daten ca.
  2,76 MB/Tag bei 1 Hz (ca. 19,35 MB pro Woche). Altlogs mit hoeheren
  Frequenzen koennen groesser sein; das Laden einer langen Historie kann
  einige Zeit dauern.

### SD-Karte sicher entnehmen / Geraet ausschalten

1. Im Livegraph auf das Display tippen, dann **Log** oeffnen.
2. **Safely Eject** antippen. Ab jetzt werden keine neuen Samples mehr
   auf die SD-Warteschlange gelegt. Die Messung laeuft trotzdem weiter.
3. Der Worker beendet noch laufende Dateizugriffe, schliesst alle offenen
   History-Reader, verwirft unbeendete History-Auftraege und schreibt
   alle zuvor akzeptierten Records aus RAM-Puffer und Queue. Jeder
   Schreibblock wird synchronisiert, geschlossen und komplett zurueckgelesen.
4. Sobald alle Daten bestaetigt, die Queue leer und die Dateideskriptoren
   geschlossen sind, wird die Karte mit SD_MMC.end() abgemeldet.
   Die Firmware prueft, ob der Treiber danach CARD_NONE meldet.
5. Erst bei gruener Schaltflaeche **Ausgeworfen - Neustart zum Loggen**
   und Status **SD kann entnommen werden | Log pausiert** darfst du
   das Geraet ausschalten bzw. die SD-Karte entnehmen.
6. Bei **Auswurf fehlgeschlagen - NICHT entnehmen** bleiben die noch nicht
   bestaetigten Daten im RAM. Die Karte darf nicht entnommen werden.
   Mit **Retry Eject** erneut versuchen. Es erfolgen bis dahin keine
   weiteren automatischen SD-Zugriffe und keine neuen Log-Samples.
   Serielle Ausgabe bei anhaltenden Fehlern sichern.
7. Fuer die weitere Aufnahme: Karte einlegen (vorzugsweise Geraet aus),
   neu starten und Uhrzeit ggf. neu einstellen.

Nach erfolgreichem Eject bleibt Logging bis zum Neustart deaktiviert.
Die Live-Graphen und digitalen Werte laufen weiter; neue Historienabfragen
sind deaktiviert. Bereits geladene Historie im RAM bleibt erhalten.
Ein abgebrochener Historien-Leseauftrag wird als solcher gemeldet.

**Grenzen:** Safely Eject hilft nur bei eingebundener SD-Karte.
Es behebt keinen bestehenden Mount-Fehler. Bei einem ploetzlichen
Stromausfall kann die Routine nicht mehr sicher ausgefuehrt werden.
Auch eine erfolgreich synchronisierte Schreibung ist keine Garantie
gegen defekte Karten oder internen Karten-Cache. SD_MMC.end() hat im
Arduino-Framework in dieser Version keinen Fehler-Rueckgabewert;
CARD_NONE bestaetigt nur den vom Treiber gemeldeten Zustand.
Fuer ungeplante Stromunterbrechungen ist eine gepufferte Versorgung mit
Stromausfall-Erkennung und ausreichend Zeit fuer den Auswurf sinnvoll.
Eine High-Endurance-Karte kann bei regelmaessiger Aufzeichnung sinnvoll sein.
Keine automatische Formatierung, keine automatische Loeschung von Logs.

### Zeitbasis und Format

Zwei getrennte Zeitbasen:

- **Betriebszeit:** Monotoner uint64-Millisekundentick. Die Historie verwendet
  Zeitfenster in Sekunden, nicht die Anzahl der Messwerte. Beim Lesen werden
  die alten v1/v2-Sekundenticks mit 1000 multipliziert. Nach einem Neustart
  wird an den letzten gueltigen Tick plus einer Sekunde angeknuepft.
  Ausgeschaltete Zeit ist unbekannt. "Letzte 1 h ... 7 Tage" bedeutet
  weiterhin **Betriebszeit**.
- **Datum/Uhrzeit:** Manuell gestellte lokale Kalenderzeit. Der Sekundentick
  wird zusammen mit den Millisekunden beim Erfassen des Sensorwerts
  gespeichert, nicht beim SD-Schreiben. Uhrzeitkorrekturen (auch rueckwaerts)
  veraendern die monotone Betriebszeit und den Historienindex nicht.

Ohne batteriegepufferte RTC oder NTP ist die Zeit nach Stromausfall oder
Neustart unbekannt. Die Firmware markiert sie deshalb als unbekannt, bis sie
erneut gestellt wird. Vorher gemessene Werte werden erfasst, bekommen aber
keinen geratenen Zeitstempel. Gleiches gilt fuer v1-Altdaten.
Sommer-/Winterzeit und Zeitzone werden nicht automatisch umgerechnet.

Binaerrecord v3 (32 Byte, Little Endian):

| Byte | Typ | Bedeutung |
|---|---|---|
| 0..7 | uint64 | logische Betriebszeit in ms |
| 8..11 | IEEE754 float32 | Temperatur C |
| 12..15 | IEEE754 float32 | rel. Feuchte % |
| 16..19 | IEEE754 float32 | lokaler Druck hPa |
| 20..23 | uint32 | lokaler Kalenderzeitstempel in Sekunden, 0 = unbekannt |
| 24..27 | uint32 | Millisekunden 0..999, bei unbekannter Zeit 0 |
| 28..31 | uint32 | CRC32 der ersten 28 Bytes (IEEE/zlib) |

Die Formatversionen v1 (20 Byte) und v2 (24 Byte) bleiben lesbar.
Die Dateinamen sind getrennt. Falls Altlogs einen ueberlappenden Betriebstick
haben (z.B. von einem anderen Geraet), bleiben sie als Archiv erhalten,
werden aber nicht mit dem aktuellen Zeitstrahl vermischt. Die Historie
aggregiert Min/Max/Mittelwert pro 480 Zeitspalten unabhaengig von der Rate.

### CSV-Export am PC

Die binaeren Aufzeichnungen koennen mit dem beigefuegten Python-Skript in
CSV konvertiert werden. Es funktioniert mit v1, v2 und v3. Ungueltige oder
unvollstaendige Records werden gezaehlt und ignoriert. Keine Drittbibliotheken.

    python tools/log_to_csv.py sensordash-v3.bin messwerte.csv

Fuer deutsches Excel mit Semikolon, Dezimalkomma und deutschem Datum:

    python tools/log_to_csv.py sensordash-v3.bin messwerte.csv --excel-de

Alt- und Neudaten aus derselben Aufzeichnung in einer CSV:

    python tools/log_to_csv.py sensordash-v3.bin messwerte.csv --legacy sensordash-v1.bin --legacy sensordash-v2.bin --excel-de

Nur vorhandene Altlogs angeben. Beispiel (Excel DE bei 1 Hz):

    datum;uhrzeit;betrieb_s;temperatur_c;feuchte_prozent;druck_hpa
    17.12.2026;14:30:00,000;501;23,4;46,2;982,4
    17.12.2026;14:30:01,000;502;23,4;46,2;982,4
    17.12.2026;14:30:02,000;503;23,5;46,1;982,4

Altdaten haben keine erfundene Nachkommastelle bei Datum/Uhrzeit; v1 und
Messungen mit nicht gestellter Uhr haben weiterhin leere Zeitfelder.
Ohne --excel-de nutzt der Export YYYY-MM-DD, Punkt als Dezimalzeichen
und Komma als Trennzeichen. Der Betriebstick bleibt in Sekunden mit
bis zu drei Nachkommastellen enthalten.

## Module

| Modul | Aufgabe |
|---|---|
| main.cpp | Koordination von Scheduler, Touch, Sensor, Display und Log |
| SampleScheduler.h | Festes 1-Hz-Raster und monotone Betriebszeit |
| GraphSmoother.h | Gleitender Mittelwert nur beim Rendern |
| AppConfig.h | Hardware, Mapping, Timing und Log-Parameter |
| Measurements.h | gemeinsamer Messwertdatensatz |
| BmeSensor.cpp/.h | Forced-Mode-Sensor, Fehlerbehandlung |
| GraphBuffer.cpp/.h | Rohwert-Ringpuffer und dynamisches Mapping |
| Display.cpp/.h | LCD/Sprite, Rendern von Live- und historischen Graphen |
| TouchInput.cpp/.h, TouchGeometry.h | FT6336U, Koordinaten und Rechtecke |
| UI.cpp/.h, OverlayState.h | Kopfzeile, Menues, Farbpalette, Mapping- und Zeit-Editor |
| GraphSettings.h | Graphbereiche, Farben, Sichtbarkeit, Smooth, Validierung |
| NumberEntry.cpp/.h | Numerische Touch-Tastatur, Vorzeichen und Dezimalwerte |
| SettingsStore.cpp/.h | Versionierte, dauerhafte Graph-Einstellungen im NVS |
| SdLogger.cpp/.h, LogInfo.h | SD-Task, Queue, Batches, Fehlerstatus, sicherer Auswurf |
| SdSyncWrite.cpp/.h | Gepruefte POSIX-Blockschreibung mit fsync und close |
| CivilClock.cpp/.h | lokale Kalenderzeit, Datumskontrolle, millis-Ueberlauf |
| LogRecord.cpp/.h | v1/v2/v3-Formate, Subsekunden, CRC |
| HistoryBuffer.cpp/.h | Min/Max/Mittelwert-Aggregation und je Spalte ein echter Cursor-Messdatensatz |
| HistoryCursor.h | Hold/Drag/Release-Zustand und Cursor-X-Position |

## Teststatus / Inbetriebnahme

Neuen Projektordner **SensorDASH_HistoryCursor** oeffnen. Keine CPP-Dateien aus
alten Stufen im src-Ordner belassen.

    pio run -e es3c40p
    pio run -e es3c40p -t upload
    pio device monitor -b 115200

Erfolgreich getestete Hostlogik: dynamisches Mapping, Ringpuffer, Farben
(exakt RGB565 fuer Ziffern), Zahleneingabe, Touchtransformation, Overlay,
Kalender inkl. Schaltjahre, millis-Ueberlauf, CRC32 und Historie (7 Tage).
Der feste 1-Hz-Scheduler wurde auf verpasste Messslots und millis-Ueberlauf
geprueft. Glattung, Rohwert-Unveraendertheit, Lueckenbehandlung und
Migration der bisherigen NVS-Einstellungen sind getestet. UI-Pfade, NVS und SD mit v1/v2/v3-Dateien wurden in RAM-Mocks
simuliert. Die SD-Mocks testen zusaetzlich die Mount-Fallbacks, getrennte Pin-/Mount-/Karten-/Datei-/RAM-Fehler und die adaptive Pufferwahl. Der Python-CSV-Test prueft auch fehlende Zeitstempel,
Mitternachtswechsel, Zeitkorrektur, Millisekunden, Excel-DE und CRC. Die Safe-Eject-Tests pruefen volle RAM-Puffer und Queues, History-Abbruch,
Schreib-/Sync- und Ruecklesefehler, Retry, abgemeldeten SD-Status, gestoppte
Dateizugriffe und Logkontinuitaet nach Neustart. Die POSIX-Schreibroutine
wurde zusaetzlich mit echten Dateien am PC getestet.
Die Cursor-Tests pruefen Hold/Drag/Release, einzelne Menuetaps, I2C-Fehler,
exakte RGB565-Farben, Auswahl des naechsten CRC-gueltigen Records,
v1/v2/v3-Zeitfelder, leere Spalten und unveraenderte Rohwerte bei Smooth.
Die Test-Stubs werden nicht in die ESP32-Firmware eingebunden.

    g++ -std=c++11 -O2 -Iinclude src/GraphBuffer.cpp src/LogRecord.cpp src/HistoryBuffer.cpp src/NumberEntry.cpp src/CivilClock.cpp tests/test_logic.cpp -o test_logic
    ./test_logic
    g++ -std=c++11 -O2 -Itests/host_stubs -Iinclude src/UI.cpp src/SettingsStore.cpp src/NumberEntry.cpp src/CivilClock.cpp src/HistoryBuffer.cpp src/LogRecord.cpp tests/test_ui.cpp -o test_ui
    ./test_ui
    g++ -std=c++11 -O2 -Itests/host_stubs -Iinclude src/TouchInput.cpp tests/test_touch.cpp -o test_touch
    ./test_touch
    g++ -std=c++11 -O2 -DARDUINO_ARCH_ESP32 -Itests/host_stubs -Iinclude src/HistoryBuffer.cpp src/LogRecord.cpp src/CivilClock.cpp tests/test_cursor_ram.cpp -o test_cursor_ram
    ./test_cursor_ram
    g++ -std=c++11 -O2 -DSENSORDASH_HOST_TEST -Itests/host_stubs -Iinclude src/SdLogger.cpp src/LogRecord.cpp src/CivilClock.cpp src/HistoryBuffer.cpp tests/test_sd.cpp -o test_sd
    ./test_sd
    g++ -std=c++11 -O2 -Iinclude src/SdSyncWrite.cpp tests/test_sync.cpp -o test_sync
    ./test_sync
    python tests/test_csv.py

Kein echter PlatformIO-Gesamtbuild und Hardwaretest in der
Erstellungsumgebung moeglich. Bitte am Board insbesondere testen:
- View: Graphfarbe wechseln, auch Schrift muss dieselbe Farbe zeigen.
- View > Map: je Graph neue Bereiche speichern und im Graph pruefen.
- Settings > Smooth: 3/5/10 fuer jeden Graphen einstellen und deaktivieren; Rohwerte im CSV pruefen.
- Settings > Time: Tag, Monat, Jahr, Stunden, Minuten, Sekunden einstellen.
- Nach mehreren Messungen Safely Eject druecken und auf die gruene Freigabe
  mit leerem Puffer warten. Livewerte muessen weiterlaufen. Geraet ausschalten,
  SD-Karte entnehmen und v3-File per CSV-Skript exportieren:
  Zeitstempel, Subsekunden und letzte gespeicherte Messungen pruefen.
- ESP32 mit eingelegter Karte neu starten. Aufzeichnung muss anknuepfen.
  Graph-Einstellungen bleiben; die Uhr muss neu gestellt werden.
- Alte SD-Karte und v1/v2-Dateien weiterverwenden, Logansicht abrufen.
- Im geladenen Loggraph kurz tippen (Buttons) und dann halten
  (Cursor und historische Kopfzeile), langsam seitlich ziehen und loslassen.
  Rohwerte mit dem CSV-Export und Zeitstempeln vergleichen. Leere Spalten
  pruefen. Livezahl muss waehrenddessen weiter aktualisiert werden.
- Falls die Touchkoordinaten nicht zur Darstellung passen, siehe Touch-Hinweise.

Hardware-Pinbelegung: https://www.lcdwiki.com/4.0inch_ESP32-S3_Display
SDMMC: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/sdmmc.html
Preferences: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/preferences.html
