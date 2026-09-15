# Wordclock V2

## Ziele

Die V2-Firmware trennt interne Uhrzeit, Kalender, Bedienung und Darstellung voneinander. Die Wortdarstellung darf die interne Uhrzeit niemals verändern.

Geplante Funktionen:

- drei Taster: Minus, OK/Menu, Plus
- vier Minuten-LEDs fuer Restminuten 1 bis 4
- Sekunden anzeigen und beim Einstellen auf 00 setzen
- 24-Stunden-interne Uhrzeit
- Datum/Kalender inklusive Schaltjahren
- automatische Sommer-/Winterzeit optional abschaltbar
- Gangkorrektur in ppm, persistent im EEPROM
- automatische Tests fuer Zeit- und Kalendergrenzen

## Bedienkonzept

Normalbetrieb:

- kurzer Druck auf OK: Sekunden kurz anzeigen
- langer Druck auf OK: Einstellmenue oeffnen

Im Menue:

- Minus: Wert verringern
- Plus: Wert erhoehen
- OK kurz: Wert uebernehmen / naechster Menuepunkt
- OK lang: speichern und Menue verlassen

Vorgesehene Menuepunkte:

1. H - Stunde 00..23
2. MIN - Minute 00..59
3. SEC - Sekunden; Plus oder Minus setzt auf 00
4. DAY - Tag
5. MON - Monat
6. YR - Jahr
7. DST - automatische CET/CEST-Umschaltung ON/OFF
8. CAL - Gangkorrektur in ppm

## Zeitmodell

Die interne Zeit wird als 24-Stunden-Zeit gespeichert. Der 1-Hz-Timer erzeugt nur einen Tick. Die eigentliche Fortschaltung geschieht ausserhalb der ISR.

Die ISR darf keine Wortclock-Darstellungslogik enthalten.

Gemeinsam zwischen ISR und Hauptprogramm verwendete Variablen muessen `volatile` sein. Mehrbyte-Daten muessen atomar uebernommen werden.

## Wortdarstellung

Die Wortanzeige arbeitet mit Fuenf-Minuten-Bloecken und rundet nicht.

```text
five_minute_block = minute / 5
minute_leds       = minute % 5
```

Die vier Minuten-LEDs zeigen damit die Restminuten 1 bis 4 an.

Beispiele:

| Uhrzeit | Wortanzeige | Minuten-LEDs |
|---|---|---:|
| 05:54 | ZEHN VOR SECHS | 4 |
| 05:55 | FUENF VOR SECHS | 0 |
| 05:56 | FUENF VOR SECHS | 1 |
| 05:57 | FUENF VOR SECHS | 2 |
| 05:58 | FUENF VOR SECHS | 3 |
| 05:59 | FUENF VOR SECHS | 4 |
| 06:00 | SECHS UHR | 0 |
| 06:01 | SECHS UHR | 1 |
| 06:02 | SECHS UHR | 2 |
| 06:03 | SECHS UHR | 3 |

Die fuer die Wortanzeige verwendete Stunde wird nur fuer Bloecke erhoeht, die sprachlich bereits auf die kommende Stunde verweisen.

Die Sonderform EIN/EINS wird explizit behandelt:

- 01:00 -> EIN UHR
- 01:05 -> FUENF NACH EINS
- 12:55 -> FUENF VOR EINS
- 13:00 -> EIN UHR

## Kalender und DST

Der Kalender kennt Tag, Monat und Jahr sowie Schaltjahre.

Bei `DST = ON` gilt die europaeische CET/CEST-Regel:

- Beginn: letzter Sonntag im Maerz
- Ende: letzter Sonntag im Oktober

Ein eigener DST-Zustand verhindert, dass eine Zeitumstellung innerhalb der wiederholten Stunde mehrfach angewendet wird.

Bei `DST = OFF` erfolgt keinerlei automatische Zeitumstellung.

## Gangkorrektur

Die Korrektur wird als vorzeichenbehafteter ppm-Wert gespeichert.

- positiver Wert: Software-Uhr beschleunigen
- negativer Wert: Software-Uhr verlangsamen

Die Korrektur wird ueber einen Fehlerakkumulator umgesetzt. Der Timerquarz selbst wird nicht bei jedem Tick umprogrammiert.

Der ppm-Wert wird im EEPROM gespeichert.

## Display-Sicherheit

Die LED-Matrix wird aus einem Frontbuffer gelesen. Neue Bilder werden in einem Backbuffer aufgebaut und atomar uebernommen. Damit liest die Display-ISR keine halb aktualisierten 16-Bit-Spaltenwerte.

## Hardware

Die konkrete Pinbelegung fuer die zwei zusaetzlichen Taster und vier Minuten-LEDs wird erst festgelegt, nachdem die tatsaechliche Verdrahtung der vorhandenen Platine abgeglichen wurde.

Die TOSC-Pins des 32,768-kHz-Uhrenquarzes duerfen nicht anderweitig verwendet werden.

## Tests

Die Zeitdarstellung soll auf dem Host ohne AVR-Hardware testbar sein.

Mindestens folgende Regressionen werden automatisch getestet:

- alle 1440 Minuten eines Tages erzeugen eine gueltige Wortanzeige
- 05:54 bis 06:03
- 11:54 bis 12:03
- 12:54 bis 13:03
- 23:54 bis 00:03
- EIN/EINS-Sonderfaelle
- 23:59:59 -> 00:00:00 mit Datumswechsel
- Februar in Normal- und Schaltjahren
- Monats- und Jahreswechsel
- DST-Start und DST-Ende bei DST=ON
- keinerlei DST-Aenderung bei DST=OFF
- positive und negative ppm-Korrektur

## Repository-Workflow

- `main`: stabile Version
- `feature/wordclock-v2`: Entwicklung von V2
- GitHub Actions baut die AVR-Firmware bei Push und Pull Request
- generierte `.o`, `.elf`, `.hex`, `.eep`, `.d` usw. werden nicht versioniert
- fertige HEX-Dateien werden als CI-Artefakt bereitgestellt
