# Wordclock V2 – Bedienung und Funktionsbeschreibung

Diese Datei beschreibt den aktuellen Entwicklungsstand der Wordclock-V2-Firmware im Branch `feature/wordclock-v2`.

> **Wichtig:** Die Logik, Einstellungen und Menüzustände sind implementiert und automatisiert testbar. Die endgültige Anbindung der drei realen Taster, der vier zusätzlichen Minuten-LEDs und die Darstellung des neuen Menüs auf der Matrix sind noch nicht abgeschlossen. Die unten beschriebene Bedienung ist daher das vorgesehene Bedienkonzept für den finalen Hardwarestand.

---

## 1. Ziel der V2-Firmware

Die V2-Firmware trennt Uhrzeit, Kalender, Bedienung, Einstellungen und Anzeige voneinander. Die interne Uhrzeit wird nicht mehr direkt durch die Wortdarstellung beeinflusst.

Wesentliche Funktionen:

- interne 24-Stunden-Uhrzeit
- Datum und Kalender für 2000 bis 2099
- Schaltjahre
- optionale automatische EU-Sommer-/Winterzeit
- Gangkorrektur in ppm
- persistente Einstellungen im EEPROM
- drei-Taster-Bedienkonzept: Minus / OK-Menü / Plus
- Sekundenanzeige und Sekunden-Reset auf `00`
- vier Minuten-LEDs für Restminuten 1 bis 4
- `ES IST` ein-/ausschaltbar
- drei `UHR`-Anzeigemodi
- Nachtabschaltung mit frei einstellbarer Aus- und Einschaltzeit
- Demo-Modus
- `DELÜKS`-Startanzeige
- automatisierte Tests für Zeit-, Kalender-, DST-, Menü- und Anzeigegrenzen

---

## 2. Anzeige der Uhrzeit

Die Wortanzeige arbeitet mit vollständigen Fünf-Minuten-Blöcken und rundet die aktuelle Zeit nicht.

```text
five_minute_block = minute / 5
minute_leds       = minute % 5
```

Die vier zusätzlichen Minuten-LEDs zeigen die Restminuten 1 bis 4 an.

Beispiele:

| Uhrzeit | Wortanzeige | Minuten-LEDs |
|---|---|---:|
| 05:54 | ZEHN VOR SECHS | 4 |
| 05:55 | FÜNF VOR SECHS | 0 |
| 05:56 | FÜNF VOR SECHS | 1 |
| 05:57 | FÜNF VOR SECHS | 2 |
| 05:58 | FÜNF VOR SECHS | 3 |
| 05:59 | FÜNF VOR SECHS | 4 |
| 06:00 | SECHS UHR | 0 |
| 06:01 | SECHS UHR | 1 |
| 06:02 | SECHS UHR | 2 |
| 06:03 | SECHS UHR | 3 |
| 06:04 | SECHS UHR | 4 |
| 06:05 | FÜNF NACH SECHS | 0 |

Die für die Wortanzeige verwendete Stunde wird nur dann auf die kommende Stunde verschoben, wenn die jeweilige Formulierung sprachlich bereits auf diese Stunde verweist.

### EIN / EINS

Die Sonderform wird explizit behandelt:

- `01:00` → `EIN UHR`
- `01:05` → `FÜNF NACH EINS`
- `12:55` → `FÜNF VOR EINS`
- `13:00` → `EIN UHR`

---

## 3. Startverhalten

Nach dem Einschalten zeigt die Matrix für ungefähr drei Sekunden:

```text
DELÜKS
```

Danach wechselt die Firmware automatisch zur normalen Uhranzeige.

Die echte Uhrzeit läuft währenddessen intern weiter.

---

## 4. Vorgesehenes Drei-Taster-Bedienkonzept

Geplant sind drei Taster:

| Taster | Funktion |
|---|---|
| `−` | Wert verringern |
| `OK / MENU` | bestätigen / nächsten Menüpunkt wählen |
| `+` | Wert erhöhen |

### Normalbetrieb

- kurzer Druck auf `OK`: Sekunden kurz anzeigen
- langer Druck auf `OK`: Einstellmenü öffnen

### Im Menü

- `−`: aktuellen Wert verringern
- `+`: aktuellen Wert erhöhen
- `OK` kurz: zum nächsten Menüpunkt
- `OK` lang: Menü verlassen und persistente Einstellungen speichern

Das Menü ist als hardwareunabhängige Zustandsmaschine bereits implementiert. Die reale Taster-Pinbelegung wird erst nach dem Hardware-Pin-Test fest verdrahtet.

---

## 5. Menüpunkte

| Menü | Bedeutung | Bereich / Verhalten |
|---|---|---|
| `H` | Stunde | `00..23` |
| `MIN` | Minute | `00..59` |
| `SEC` | Sekunden | `+` oder `−` setzt auf `00` |
| `DAY` | Tag | gültiger Tag des Monats |
| `MON` | Monat | `1..12` |
| `YR` | Jahr | `2000..2099` |
| `DST` | automatische Sommer-/Winterzeit | `OFF / ON` |
| `CAL` | Gangkorrektur | `-999..+999 ppm` |
| `ES` | `ES IST` anzeigen | `OFF / ON` |
| `UHR` | Verhalten des Wortes `UHR` | `ALWAYS / EXACT / OFF` |
| `NIGHT` | Nachtabschaltung | `OFF / ON` |
| `OFFH` | Stunde für Display AUS | `00..23` |
| `OFFM` | Minute für Display AUS | `00..59` |
| `ONH` | Stunde für Display AN | `00..23` |
| `ONM` | Minute für Display AN | `00..59` |
| `DEMO` | Demo-Modus | `OFF / ON` |

Beim Verlassen des Menüs mit langem `OK` wird eine Speicheranforderung erzeugt. Die persistente Konfiguration wird anschließend ins EEPROM geschrieben und zurückgelesen/verifiziert.

---

## 6. `ES IST`

`ES IST` kann unabhängig von der restlichen Zeitanzeige ein- oder ausgeschaltet werden.

Beispiel bei 06:05:

- `ES = ON` → `ES IST FÜNF NACH SECHS`
- `ES = OFF` → `FÜNF NACH SECHS`

Standard: `ON`.

---

## 7. `UHR`-Modi

Für das Wort `UHR` gibt es drei Modi.

### `ALWAYS`

`UHR` wird bei jeder normalen Wortzeitanzeige zusätzlich eingeschaltet.

Beispiele:

- `06:00` → `SECHS UHR`
- `06:05` → `FÜNF NACH SECHS UHR`
- `06:30` → `HALB SIEBEN UHR`

### `EXACT`

`UHR` wird nur im vollen Fünf-Minuten-Block der Stunde angezeigt.

Da die Restminuten 1 bis 4 separat über die vier Minuten-LEDs dargestellt werden, gilt dieser Modus für `:00` bis `:04`.

Beispiele:

- `06:00` → `SECHS UHR`, 0 Minuten-LEDs
- `06:03` → `SECHS UHR`, 3 Minuten-LEDs
- `06:05` → `FÜNF NACH SECHS`, 0 Minuten-LEDs

### `OFF`

`UHR` wird nie angezeigt.

Standard: `EXACT`.

---

## 8. Nachtabschaltung

Die Nachtabschaltung schaltet ausschließlich die LED-Matrix dunkel. Uhrzeit, Datum, DST und Gangkorrektur laufen intern normal weiter.

Standardwerte:

```text
NIGHT = OFF
OFF   = 23:00
ON    = 06:00
```

Wird `NIGHT` aktiviert, ist das Display im konfigurierten Zeitraum dunkel.

Das Zeitfenster darf über Mitternacht laufen, zum Beispiel `23:00` bis `06:00`.

Sind Aus- und Einschaltzeit identisch, wird keine Nachtabschaltung angewendet.

---

## 9. Demo-Modus

Im Demo-Modus läuft die angezeigte Wortzeit automatisch durch die Fünf-Minuten-Stufen.

Beispiel:

```text
05:55
06:00
06:05
06:10
...
```

Aktuell wird pro Sekunde eine Fünf-Minuten-Stufe weitergeschaltet.

Wichtig:

- die echte interne Uhrzeit wird dabei nicht verändert
- nach Verlassen des Demo-Modus erscheint wieder die echte Zeit
- `DEMO` wird absichtlich **nicht** im EEPROM gespeichert
- nach einem Neustart startet die Uhr deshalb immer im normalen Anzeigemodus

---

## 10. Sekunden

Die interne Uhr führt Sekunden vollständig mit.

Im Einstellmenü setzt `SEC` bei `+` oder `−` die Sekunden auf exakt `00` und setzt gleichzeitig den ppm-Fehlerakkumulator zurück.

Der kurze Druck auf `OK` im Normalbetrieb ist für eine vorübergehende Sekundenanzeige vorgesehen. Die endgültige Matrixdarstellung dieses neuen Bedienmodus wird zusammen mit der realen Drei-Taster-Anbindung fertiggestellt.

---

## 11. Kalender

Die Uhr speichert intern:

- Jahr
- Monat
- Tag
- Stunde
- Minute
- Sekunde

Unterstützter Jahresbereich: `2000..2099`.

Bei Änderung von Monat oder Jahr wird ein ungültiger Tag automatisch korrigiert. Beispiel: `31.01.` → Monat auf Februar → `28.02.` bzw. `29.02.` im Schaltjahr.

---

## 12. Sommer-/Winterzeit (`DST`)

Bei `DST = ON` verwendet die Firmware die europäische CET/CEST-Regel:

- Beginn: letzter Sonntag im März, `02:00 → 03:00`
- Ende: letzter Sonntag im Oktober, `03:00 → 02:00`

Ein interner `dst_active`-Zustand verhindert eine doppelte Rückstellung innerhalb der wiederholten Stunde.

Bei `DST = OFF` erfolgt keine automatische Zeitumstellung.

---

## 13. Gangkorrektur (`CAL`, ppm)

Die Gangkorrektur wird in `ppm` (parts per million) angegeben.

- positiver Wert → Software-Uhr läuft etwas schneller
- negativer Wert → Software-Uhr läuft etwas langsamer

Die beobachtete Uhr geht ungefähr 32 Minuten pro Jahr nach. Daraus ergibt sich als derzeitiger Startwert ungefähr:

```text
CAL = +61 ppm
```

Dieser Wert ist der aktuelle Firmware-Default.

Die Korrektur erfolgt über einen Fehlerakkumulator. Der 32,768-kHz-Quarz selbst wird nicht laufend umprogrammiert.

---

## 14. EEPROM-Persistenz

Die persistente Konfiguration wird im internen EEPROM des ATmega8 gespeichert.

Aktuelle Konfigurationsversion: `3`.

Gespeichert werden:

- `DST`
- `CAL`
- `ES IST`
- `UHR`-Modus
- `NIGHT`
- Nacht-Abschaltstunde und -minute
- Nacht-Einschaltstunde und -minute

Nicht gespeichert wird:

- `DEMO`

Der EEPROM-Datensatz enthält:

- Magic-Wert
- Versionsnummer
- Plausibilitätsprüfung der Werte
- Prüfsumme

Beim Speichern wird `eeprom_update_block()` verwendet. Dadurch werden EEPROM-Zellen nur neu beschrieben, wenn sich ihr Inhalt tatsächlich ändert.

Nach dem Schreiben wird der Datensatz zurückgelesen und geprüft.

Bei einem ungültigen oder inkompatiblen EEPROM-Datensatz werden die Defaults geladen und neu gespeichert.

### Aktuelle Defaults

| Einstellung | Default |
|---|---|
| `CAL` | `+61 ppm` |
| `DST` | `OFF` |
| `ES IST` | `ON` |
| `UHR` | `EXACT` |
| `NIGHT` | `OFF` |
| Nacht AUS | `23:00` |
| Nacht AN | `06:00` |
| `DEMO` | `OFF`, nicht persistent |

---

## 15. Display-Technik

Die LED-Matrix besteht aus 12 Spalten und 10 Zeilen.

Neue Anzeigebilder werden zunächst in einem Render-/Backbuffer aufgebaut und anschließend atomar in den Frontbuffer übernommen. Die Multiplex-ISR liest dadurch keine halb aktualisierten 16-Bit-Spaltenwerte.

Der Display-Refresh bleibt von der eigentlichen Zeit- und Kalenderlogik getrennt.

---

## 16. Minuten-LEDs

Vier zusätzliche LEDs sind für Restminuten vorgesehen:

| Restminute | LEDs |
|---:|---:|
| 0 | keine |
| 1 | 1 |
| 2 | 2 |
| 3 | 3 |
| 4 | 4 |

Die Logik `minute % 5` ist bereits vorhanden.

**Noch offen:** Die vier realen Ausgangspins sind noch nicht festgelegt und die LEDs sind derzeit noch nicht angeschlossen.

---

## 17. Hardwarestatus und Pin-Diagnose

Die vorhandene Platine basiert auf dem ATmega8 und der ursprünglichen 10×12-LED-Matrix.

Noch nicht endgültig bekannt ist die Pinbelegung der drei vorhandenen Taster.

Dafür existiert ein separater Diagnose-Branch:

```text
diagnostic/button-pin-scan
```

Das Diagnoseprogramm lässt die vorhandene Matrix aktiv und zeigt bei erkanntem Tastendruck den gefundenen Port/Pin an. Dadurch muss die Uhr für die Pin-Ermittlung nicht vollständig zerlegt werden.

Die TOSC-Pins des 32,768-kHz-Uhrenquarzes dürfen nicht für Taster oder Minuten-LEDs verwendet werden.

---

## 18. Noch nicht vollständig integriert

Folgende Punkte sind bewusst noch offen:

1. reale Pinbelegung der drei Taster bestimmen
2. neues Menü an diese drei Taster anbinden
3. Menülabels und Werte sauber auf der 12×10-Matrix darstellen
4. vier Minuten-LEDs an reale freie Pins anbinden
5. regionale Wortzeit-Modi wie WEST / RUHR / OST / JESTER integrieren
6. Hardwaretest aller Funktionen auf der echten Uhr

Die regionalen Anzeigemodi sind derzeit **noch nicht Teil der produktiven V2-Logik**.

---

## 19. Automatisierte Tests

Die Kernlogik ist so aufgebaut, dass sie auf einem normalen Host-PC ohne AVR-Hardware getestet werden kann.

Unter anderem werden geprüft:

- alle 1440 Minuten eines Tages erzeugen eine gültige Wortanzeige
- Regression `05:54` bis `06:03`
- weitere Stunden-/Tagesgrenzen
- EIN/EINS-Sonderfälle
- `23:59:59 → 00:00:00` mit Datumswechsel
- Februar in Normal- und Schaltjahren
- Monats- und Jahreswechsel
- DST-Start und DST-Ende
- Verhalten bei `DST = OFF`
- positive und negative ppm-Korrektur
- Menü-Navigation und Wraparound
- Sekundenreset
- Nachtabschaltung über Mitternacht
- Nachtabschaltung innerhalb eines Tages
- Demo-Fortschaltung und Tageswechsel
- alle drei `UHR`-Modi

GitHub Actions führt Host-Tests aus und baut anschließend die AVR-Firmware für den ATmega8.

---

## 20. Repository-Workflow

- `main` – bisherige stabile Ausgangsversion
- `feature/wordclock-v2` – aktuelle V2-Entwicklung
- `diagnostic/button-pin-scan` – Diagnose-Firmware für die Tasterpins
- Pull Request `#1` bleibt bis zum Hardwareabgleich als Draft geöffnet

Generierte AVR-Dateien wie `.o`, `.elf`, `.hex`, `.eep` und `.d` werden nicht im Git-Repository versioniert.

GitHub Actions stellt fertige Firmwaredateien als Build-Artefakt bereit.

---

## 21. Grundprinzip für weitere Änderungen

Die interne Uhrzeit ist die Quelle der Wahrheit.

Anzeigeoptionen wie `ES IST`, `UHR`, Demo, Nachtmodus oder spätere regionale Sprechweisen dürfen die interne Zeit nicht verändern. Sie bestimmen ausschließlich, wie die vorhandene Zeit dargestellt wird.
