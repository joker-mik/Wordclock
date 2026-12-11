# Wordclock V2 für die Conrad-PING-PONG-Platine

Hier findet ihr den Quellcode und Hinweise zum Umbau der Conrad-PING-PONG-Platine (Artikel-Nr. 902766–62) in eine Wortuhr. Wo beim Tischtennisspiel Ball und Schläger zu sehen waren, leuchten jetzt hinter einer Buchstabenfront Wörter wie „ES IST HALB ELF“.

## Vom Spielfeld zur Uhr

Der ATmega8 steuert die 120 LEDs des Spielfelds als Matrix mit 12 Spalten und 10 Zeilen an. Die Firmware schaltet die LEDs in schneller Folge gruppenweise ein (Multiplexbetrieb). Für das Auge leuchten die ausgewählten Buchstaben gleichzeitig. So kann die Uhr die vorhandene Anzeige weiterverwenden. [Beschreibung des Ping-Pong-Bausatzes im Elektronik-Labor](https://www.elektronik-labor.de/Lernpakete/Pingpong17.html)

Inspiriert hat mich die **LED Wordclock von Martin Steppuhn**, die beim ELO-Programmierwettbewerb 2010 den dritten Platz belegte. Bei meinem Umbau sitzen der Uhrenquarz und der ursprüngliche Taster an denselben Stellen wie bei seinem Aufbau. Der 32,768-kHz-Quarz an `PB6` und `PB7` liefert über Timer2 den Sekundentakt. Der ursprüngliche Taster sitzt zwischen `K1` und `K2`. Die V2-Firmware verwendet insgesamt drei Tasten zur Bedienung: `OK`, `MINUS` und `PLUS`. [Vorbild mit Fotos der Anschlüsse](https://www.elektronik-labor.de/Elo/PingpongWordclock.html) · [Beiträge zum ELO-Programmierwettbewerb](https://www.elektronik-labor.de/Elo/ELO.html)

## Quellcode und Nutzungsrechte

Der aktuelle Quellcode liegt im Hauptverzeichnis, frühere Fassungen liegen unter `Archiv/`. Für die eigenen Beiträge des Projektinhabers gilt wie bei [Open-BM2](https://github.com/joker-mik/Open-BM2#license) die GNU General Public License, Version 3 oder nach Wahl einer späteren Version (`GPL-3.0-or-later`). Der vollständige Lizenztext steht in [LICENSE](LICENSE).

Die Firmware baut auf Code von EMSYSTECH auf. [main.c](main.c) weist für diesen Code auf eine Beschränkung auf nichtkommerzielle Nutzung hin. Die GPL-Freigabe der eigenen Beiträge umfasst diese übernommenen Bestandteile nicht.

## 1. Aktueller Stand

Implementiert und auf `main` integriert sind unter anderem:

- interne 24-Stunden-Uhr mit Sekunden
- Kalender 2000 bis 2099 inklusive Schaltjahren
- automatische EU-Sommer-/Winterzeit optional
- Gangkorrektur in ppm, Default `+61 ppm`
- drei reale Taster an `PD0`, `PD1`, `PD2`
- kurzer `OK`-Druck zeigt die Sekunden für 5 Sekunden
- langer `OK`-Druck öffnet das Einstellmenü
- Auto-Repeat für `PLUS` und `MINUS`: nach ungefähr 0,5 s Halten etwa 4 Schritte pro Sekunde
- bei `CAL`: Einzelklick `±1 ppm`, gehaltene Taste `±10 ppm` je Auto-Repeat-Schritt
- zwei Minutenanzeige-Modi über `MIN = 00/01`: gerundete Wortzeit ohne Restminuten-LEDs oder vier Restminuten-LEDs
- regionale Wortzeitmodi `OST`, `WES`, `RUH`, `SCH`, `ZUF`
- `ZWANZIG` für die Rhein-Ruhr-Sprechweise bei :20 und :40
- `ES IST` ein-/ausschaltbar
- drei `UHR`-Modi
- Nachtabschaltung
- Demo-Modus
- Display-/LED-Testmodus unter `DSP`
- `DELÜKS`-Startanzeige
- EEPROM-Persistenz für dauerhafte Einstellungen
- automatisierte Host-Tests und AVR-Build über GitHub Actions

Der aktuelle geprüfte AVR-Build des Root-Aufbaus benötigt:

```text
Program: 6262 / 8192 Byte
Reserve: 1930 Byte
Data:     262 / 1024 Byte
EEPROM:    14 Byte
```

Der Flash des ATmega8 besitzt damit weiterhin Reserve. Die Wortmasken werden kompakt über eine gemeinsame `set_word()`-Routine gesetzt, statt jedes Wort als Folge einzelner Spaltenoperationen zu expandieren. Neue Funktionen sollten trotzdem immer gegen die tatsächliche Buildgröße geprüft werden.

---

## 2. Hardware und Pinbelegung

### Taster

Die drei Taster verwenden die internen Pull-ups und sind aktiv-low:

| Funktion | GPIO |
|---|---|
| `OK` | `PD0` |
| `MINUS` | `PD1` |
| `PLUS` | `PD2` |

### Minuten-LEDs

Die vier zusätzlichen Minuten-LEDs sind in der Firmware wie folgt zugeordnet:

| LED | GPIO | Bedeutung |
|---|---|---|
| LED 1 | `PD3` | Restminute 1 |
| LED 2 | `PC4` | Restminute 2 |
| LED 3 | `PC5` | Restminute 3 |
| LED 4 | `PB5` | Restminute 4 |

Bei `MIN = 01` werden die LEDs kumulativ angesteuert:

```text
0 Minuten → keine LED
1 Minute  → LED 1
2 Minuten → LED 1 + 2
3 Minuten → LED 1 + 2 + 3
4 Minuten → LED 1 + 2 + 3 + 4
```

Bei `MIN = 00` bleiben die vier Restminuten-LEDs aus. Stattdessen wird die Wortzeit auf den nächstliegenden Fünf-Minuten-Schritt gerundet; die Umschaltung zum nächsten Block erfolgt jeweils bei 2 Minuten 30 Sekunden.

`PB5` ist gleichzeitig der ISP-SCK-Pin. Die LED-Beschaltung darf die Programmierung per USBasp deshalb nicht zu stark belasten.

#### Vorwiderstände der Minuten-LEDs

Für jede der vier Minuten-LEDs wird ein **eigener Vorwiderstand** verwendet. Für die im Schaltplan gezeigte Versorgung von ungefähr 4,5 V gilt folgende Empfehlung:

| Widerstand | Verwendung |
|---:|---|
| **1 kΩ** | **empfohlen; ausreichend hell und geringe Belastung der AVR-Ausgänge** |
| `680 Ω` | mögliche hellere Alternative |
| `470 Ω` | nur verwenden, wenn die LEDs mit 680 Ω bzw. 1 kΩ zu dunkel sind |

Die Standardbestückung soll daher aus **4 × 1 kΩ** bestehen.

Anschluss pro LED:

```text
GPIO ── 1 kΩ ──|>|── GND
                LED
```

Die Firmware schaltet die Minuten-LEDs active-high: GPIO `HIGH` bedeutet LED an.

Besonders bei LED 4 an `PB5/SCK` ist der empfohlene Wert von **1 kΩ** sinnvoll, um die ISP-/USBasp-Leitung möglichst wenig zu belasten. Während des Programmierens kann diese LED kurz flackern.

### Matrix / 4094

| Funktion | GPIO |
|---|---|
| 4094 DATA | `PB4` |
| 4094 CLK | `PB3` |
| 4094 STROBE | `PB2` |
| Matrix-Zeilenbits | `PC0..PC3`, `PD4..PD7`, `PB0..PB1` |

Die Matrix-ISR verändert die Minuten-LED-Pins `PD3`, `PC4`, `PC5`, `PB5` nicht.

### Uhrenquarz / reservierte Pins

`PB6` und `PB7` sind für den externen 32,768-kHz-Uhrenquarz reserviert. `PC6` bleibt Reset. Diese Pins werden nicht für Taster oder Minuten-LEDs verwendet.

---

## 3. Bedienung

### Normalbetrieb

- `OK` kurz → Sekunden für 5 Sekunden anzeigen
- `OK` lang → Menü öffnen
- `MIN = 00` → Minuten-LEDs bleiben aus; die Wortzeit wird bei `xx:x2:30` auf den nächsten Fünf-Minuten-Schritt umgeschaltet
- `MIN = 01` → Minuten-LEDs zeigen parallel `minute % 5`

### Menü – Navigation

Solange ein Menüpunkt nur ausgewählt ist:

- `PLUS` → nächster Menüpunkt
- `MINUS` → vorheriger Menüpunkt
- `OK` kurz → ausgewählten Menüpunkt bearbeiten
- `OK` lang → Menü verlassen und Speichern anfordern

Während ein Menüpunkt bearbeitet wird:

- `PLUS` / `MINUS` kurz → Wert um einen Schritt ändern
- `PLUS` / `MINUS` halten → nach ungefähr 0,5 s Auto-Repeat mit etwa 4 Schritten pro Sekunde
- `OK` kurz → nächstes Feld; beim letzten Feld Bearbeitung beenden
- `OK` lang → Menü verlassen und Speichern anfordern

Der Auto-Repeat ist bewusst langsam genug, damit sich beispielsweise Stunde und Minute kontrolliert einstellen lassen. Eine Ausnahme ist `CAL`: Dort bleibt ein kurzer Tastendruck bei `±1 ppm`, während jeder Auto-Repeat-Schritt beim Halten `±10 ppm` verändert. So können große Korrekturen schnell angefahren und anschließend mit Einzelklicks fein eingestellt werden.

Nach ungefähr 30 Sekunden ohne Bedienung wird das Menü ebenfalls beendet und gespeichert.

---

## 4. Menübaum

Die sichtbaren Hauptlabels sind auf maximal drei Zeichen ausgelegt:

```text
MENÜ
├── ZEI  Zeit
│   ├── Stunde   00..23
│   ├── Minute   00..59
│   └── Sekunde  PLUS/MINUS setzt auf 00
│
├── DAT  Datum
│   ├── Tag
│   ├── Monat
│   └── Jahr      2000..2099
│
├── DST  automatische EU-Sommerzeit
│   └── 00 / 01
│
├── CAL  Gangkorrektur
│   └── -999..+999 ppm; kurz ±1, halten ±10 je Repeat
│
├── ES   "ES IST" anzeigen
│   └── 00 / 01
│
├── UHR  UHR-Modus
│   ├── 00  OFF
│   ├── 01  ALWAYS
│   └── 02  EXACT
│
├── REG  Regionalmodus
│   ├── OST
│   ├── WES
│   ├── RUH
│   ├── SCH
│   └── ZUF
│
├── NGT  Nachtmodus
│   ├── 00 / 01
│   ├── AUS
│   ├── Ausschalt-Stunde
│   ├── Ausschalt-Minute
│   ├── AN
│   ├── Einschalt-Stunde
│   └── Einschalt-Minute
│
├── DEM  Demo-Modus
│   └── 00 / 01
│
├── MIN  Minutenanzeige
│   ├── 00  keine Restminuten-LEDs; Rundung bei 2:30
│   └── 01  vier Restminuten-LEDs
│
└── LED  Display-/LED-Test
    ├── OFF
    ├── ALL
    ├── ROWS
    ├── COLUMNS
    ├── PIXELS
    └── UHR
```

Das Label `ES` wird absichtlich linksbündig dargestellt. Die 3×5-Menüschrift verwendet für `I` wieder Querbalken oben und unten. Der frühere `P`-Glyph war nur für das alte Label `DSP` nötig und wurde entfernt. Der Schwaben-Modus wird als `SCH` angezeigt.

---

## 5. Wortanzeige und Minutenlogik

Der Menüpunkt `MIN` legt fest, wie Minuten zwischen den Fünf-Minuten-Wörtern dargestellt werden.

### `MIN = 00` – ohne Restminuten-LEDs

Bei `00` sind keine Minuten-LEDs vorgesehen. Die vier Ausgänge bleiben daher aus. Die Wortzeit wird auf den nächstliegenden Fünf-Minuten-Schritt gerundet. Die Umschaltung zum nächsten Block erfolgt exakt bei **2 Minuten 30 Sekunden** innerhalb des jeweiligen Fünf-Minuten-Blocks.

Beispiel im Modus `OST`:

| Reale Uhrzeit | Wortanzeige |
|---|---|
| 02:12:29 | ZEHN NACH ZWEI |
| 02:12:30 | VIERTEL DREI |
| 02:12:31 | VIERTEL DREI |

Das gilt entsprechend an allen Fünf-Minuten-Grenzen. Beim Aufrunden über `:59` wird auch die Stunde weitergeschaltet.

### `MIN = 01` – Restminuten-LEDs

Bei `01` verwendet die Wortanzeige den bereits begonnenen Fünf-Minuten-Block. Die vier zusätzlichen LEDs zeigen die Restminuten kumulativ:

```text
block        = minute / 5
minute_leds  = minute % 5
```

Beispiele:

| Uhrzeit | Modus | Wortanzeige | Minuten-LEDs |
|---|---|---|---:|
| 05:54 | `OST` | ZEHN VOR SECHS | 4 |
| 05:55 | `OST` | FÜNF VOR SECHS | 0 |
| 05:59 | `OST` | FÜNF VOR SECHS | 4 |
| 06:00 | `OST` | SECHS UHR | 0 |
| 06:03 | `OST` | SECHS UHR | 3 |
| 06:05 | `OST` | FÜNF NACH SECHS | 0 |
| 01:20 | `RUH` | ZWANZIG NACH EINS | 0 |
| 01:40 | `RUH` | ZWANZIG VOR ZWEI | 0 |

Default ist `MIN = 00`.

Die Frontplatte besitzt das Wort `ZWANZIG`: In der zweiten Zeile steht nach `ZEHN` direkt `ZWANZIG`. Das zugehörige Layout liegt unter `Layout/UHR.pdf`.

Im Rhein-Ruhr-Modus wird dieses Wort deshalb für die regionaltypischen Formulierungen bei :20 und :40 verwendet. In den anderen Regionalmodi bleiben die jeweils vorgesehenen Formulierungen erhalten, beispielsweise `ZEHN VOR HALB ZWEI` beziehungsweise `ZEHN NACH HALB ZWEI` im West-/Schwaben-Grundschema.

### EIN / EINS

Die Sonderform ist explizit berücksichtigt:

- `01:00` → `EIN UHR`
- `01:05` → `FÜNF NACH EINS`
- `12:55` → `FÜNF VOR EINS`
- `13:00` → `EIN UHR`

---

## 6. Regionalmodi

Der Menüpunkt `REG` bietet fünf Modi. Die Sprachkonzepte orientieren sich an den gebräuchlichen deutschen Word-Clock-Varianten, unter anderem an der Übersicht auf Mikrocontroller.net: <https://www.mikrocontroller.net/articles/Word_Clock>. Maßgeblich für die tatsächliche Anzeige ist die in `wordclock_logic.c` implementierte Logik.

| Label | Modus | Verhalten |
|---|---|---|
| `OST` | Ostdeutsche Sprechweise | bei :15 `VIERTEL` zur nächsten Stunde, bei :45 `DREIVIERTEL`; :20/:40 über `ZEHN VOR/NACH HALB` |
| `WES` | West | bei :15 `VIERTEL NACH`, bei :45 `VIERTEL VOR`; :20/:40 über `ZEHN VOR/NACH HALB` |
| `RUH` | Rhein-Ruhr | wie West bei :15/:45; :20 `ZWANZIG NACH` zur aktuellen Stunde und :40 `ZWANZIG VOR` zur nächsten Stunde |
| `SCH` | Schwaben | aktuell dieselbe :15/:45- und :20/:40-Grundlogik wie `WES` |
| `ZUF` | Zufall | wählt deterministisch zwischen den vier Regionalmodi |

Die Unterschiede werden bei `01:xx` besonders gut sichtbar:

| Uhrzeit | `OST` | `WES` | `RUH` | `SCH` |
|---|---|---|---|---|
| 01:05 | FÜNF NACH EINS | FÜNF NACH EINS | FÜNF NACH EINS | FÜNF NACH EINS |
| 01:10 | ZEHN NACH EINS | ZEHN NACH EINS | ZEHN NACH EINS | ZEHN NACH EINS |
| 01:15 | VIERTEL ZWEI | VIERTEL NACH EINS | VIERTEL NACH EINS | VIERTEL NACH EINS |
| 01:20 | ZEHN VOR HALB ZWEI | ZEHN VOR HALB ZWEI | ZWANZIG NACH EINS | ZEHN VOR HALB ZWEI |
| 01:25 | FÜNF VOR HALB ZWEI | FÜNF VOR HALB ZWEI | FÜNF VOR HALB ZWEI | FÜNF VOR HALB ZWEI |
| 01:30 | HALB ZWEI | HALB ZWEI | HALB ZWEI | HALB ZWEI |
| 01:35 | FÜNF NACH HALB ZWEI | FÜNF NACH HALB ZWEI | FÜNF NACH HALB ZWEI | FÜNF NACH HALB ZWEI |
| 01:40 | ZEHN NACH HALB ZWEI | ZEHN NACH HALB ZWEI | ZWANZIG VOR ZWEI | ZEHN NACH HALB ZWEI |
| 01:45 | DREIVIERTEL ZWEI | VIERTEL VOR ZWEI | VIERTEL VOR ZWEI | VIERTEL VOR ZWEI |
| 01:50 | ZEHN VOR ZWEI | ZEHN VOR ZWEI | ZEHN VOR ZWEI | ZEHN VOR ZWEI |
| 01:55 | FÜNF VOR ZWEI | FÜNF VOR ZWEI | FÜNF VOR ZWEI | FÜNF VOR ZWEI |

### Beispiele je Sprachmodus

**OST – Ostdeutsche Sprechweise**

```text
01:15 → VIERTEL ZWEI
01:20 → ZEHN VOR HALB ZWEI
01:30 → HALB ZWEI
01:40 → ZEHN NACH HALB ZWEI
01:45 → DREIVIERTEL ZWEI
```

**WES – West**

```text
01:15 → VIERTEL NACH EINS
01:20 → ZEHN VOR HALB ZWEI
01:30 → HALB ZWEI
01:40 → ZEHN NACH HALB ZWEI
01:45 → VIERTEL VOR ZWEI
```

**RUH – Rhein-Ruhr**

```text
01:15 → VIERTEL NACH EINS
01:20 → ZWANZIG NACH EINS
01:30 → HALB ZWEI
01:40 → ZWANZIG VOR ZWEI
01:45 → VIERTEL VOR ZWEI
```

**SCH – Schwaben**

```text
01:15 → VIERTEL NACH EINS
01:20 → ZEHN VOR HALB ZWEI
01:30 → HALB ZWEI
01:40 → ZEHN NACH HALB ZWEI
01:45 → VIERTEL VOR ZWEI
```

`SCH` bildet damit aktuell bewusst dieselbe Grundlogik wie `WES` ab. Die Bezeichnung ist ein auswählbarer Regionalmodus; eine weitergehende schwäbische Sonderlogik ist derzeit nicht implementiert.

`ZUF` verwendet keine echte Zufallsquelle. Die Auswahl wird aus Stunde, Fünf-Minuten-Block und Kalendertag gebildet und ist damit reproduzierbar. Dadurch kann innerhalb einer Stunde je nach Fünf-Minuten-Block ein anderer der vier Sprachmodi verwendet werden; für `ZUF` gibt es deshalb keine feste Beispieltabelle.

Default ist `OST`.

---

## 7. `ES IST`

`ES IST` kann unabhängig von der restlichen Zeitanzeige ein- oder ausgeschaltet werden.

Beispiel bei 06:05:

- `ES = 01` → `ES IST FÜNF NACH SECHS`
- `ES = 00` → `FÜNF NACH SECHS`

Default: `ON`.

---

## 8. `UHR`-Modi

Es gibt drei Modi:

### `OFF` (`00`)

`UHR` wird nicht angezeigt.

### `ALWAYS` (`01`)

`UHR` wird zu jeder normalen Wortzeitanzeige hinzugefügt.

### `EXACT` (`02`)

`UHR` wird nur beim angezeigten exakten Stundenblock eingeblendet. Bei `MIN = 01` bleibt `UHR` beim begonnenen Fünf-Minuten-Block sichtbar; bei `MIN = 00` richtet sich die Sichtbarkeit nach der auf fünf Minuten gerundeten Wortzeit.

Default: `EXACT`.

---

## 9. Startanzeige und Sekunden

Nach dem Einschalten zeigt die Matrix ungefähr drei Sekunden:

```text
DELÜKS
```

Danach erscheint die normale Wortzeit.

### Starttext / beleuchtete LEDs anpassen (optional)

Die Startanzeige ist **kein frei darstellbarer Schriftzug im Speicher**:
Die Firmware beleuchtet gezielt die LEDs hinter den vorhandenen Buchstaben
der 12 × 10-Frontplatte. Welche Buchstaben sichtbar sind, hängt vom
physischen Layout ab. Für ein neues Wort müssen die ausgewählten Buchstaben
auf der Frontplatte an den passenden Positionen stehen.

Die aktuelle Auswahl wird in `main.c` durch dieses Makro festgelegt:

```c
#define WORD_DELUEKS set_word(3U, 6U, 0x010U)
```

Die drei Argumente von `set_word(start, len, mask)` bedeuten:

- `start = 3U`: Start bei Spaltenindex 3 (vierte Spalte, Zählung ab 0).
- `len = 6U`: sechs aufeinanderfolgende LEDs in dieser Zeile.
- `mask = 0x010U`: fünfte Matrixzeile (Bit 4, Zählung ab 0).

Die aktuelle Anzeige belegt damit die **Spalten 4 bis 9** der fünften
Zeile. Beispiele für andere Längen **in derselben Zeile**:

```c
/* 5 LEDs: Spalten 4 bis 8 */
#define WORD_DELUEKS set_word(3U, 5U, 0x010U)

/* 8 LEDs: Spalten 3 bis 10 */
#define WORD_DELUEKS set_word(2U, 8U, 0x010U)
```

Das sind **alternative Beispiele**, keine zusätzlichen Definitionen, die
gleichzeitig eingefügt werden sollen. Der bestehende Makroname kann
beibehalten werden; geändert wird die beleuchtete Position, nicht automatisch
der gedruckte Text. Für die 12 Spalten muss `start + len <= 12` gelten.

In `draw_time()` in `main.c` wird während des Starts `WORD_DELUEKS`
aufgerufen. Die Anzeigedauer wird separat in `main()` gesetzt:

```c
startup_seconds = 3U; /* 3 Sekunden */
```

Nach einer gewünschten Anpassung von Position, Länge oder Anzeigedauer
muss die Firmware neu gebaut und `main.hex` aufgespielt werden.
**Aktueller Firmwarestand:** weiterhin sechs LEDs für `DELÜKS`
und drei Sekunden Startanzeige; diese Anleitung verändert daran nichts.

Ein kurzer Druck auf `OK` zeigt die aktuellen Sekunden für 5 Sekunden numerisch auf der Matrix. Danach kehrt die Anzeige automatisch zur Wortzeit zurück.

Im Menüpunkt `ZEI` setzt `PLUS` oder `MINUS` im Sekundenfeld den Sekundenwert auf exakt `00` und setzt gleichzeitig den ppm-Korrekturakkumulator zurück.

---

## 10. Kalender und Sommer-/Winterzeit

Die interne Uhr speichert:

- Jahr
- Monat
- Tag
- Stunde
- Minute
- Sekunde

Unterstützter Jahresbereich: `2000..2099`.

Bei Änderung von Monat oder Jahr wird ein ungültiger Tag automatisch normalisiert, zum Beispiel `31.01.` beim Wechsel auf Februar.

Bei `DST = 01` gilt die europäische CET/CEST-Regel:

- Beginn: letzter Sonntag im März, `02:00 → 03:00`
- Ende: letzter Sonntag im Oktober, `03:00 → 02:00`

Ein interner `dst_active`-Zustand verhindert eine doppelte Rückstellung innerhalb der wiederholten Stunde.

Beim manuellen Einstellen von Uhrzeit oder Datum sowie beim Aktivieren von `DST` wird
dieser Zustand aus Datum und Uhrzeit aktualisiert. Auch beim Tageswechsel wird
der Zustand synchronisiert, damit eine zuvor fehlende Sommerzeit-Erkennung
spätestens am folgenden Tag korrigiert ist.

**Ausnahme:** Die Stunde `02:00–02:59` kommt am letzten Sonntag im Oktober zweimal
vor. Ohne externe Zeitquelle kann die Uhr nicht erkennen, welche der beiden
Stunden eingestellt wurde. Bei einer manuellen Einstellung in diesem Fenster
bleibt deshalb der bisherige `dst_active`-Zustand erhalten; die Uhrzeit sollte
in diesem Fall überprüft werden.

---

## 11. Gangkorrektur (`CAL`)

Die Gangkorrektur arbeitet in ppm.

- positiver Wert → Software-Uhr läuft etwas schneller
- negativer Wert → Software-Uhr läuft etwas langsamer
- Wertebereich → `-999..+999 ppm`

Aktueller Default:

```text
CAL = +61 ppm
```

Die Bedienung kombiniert schnelle Grob- und genaue Feineinstellung:

```text
PLUS kurz   → +1 ppm
MINUS kurz  → -1 ppm
PLUS halten → nach ca. 0,5 s +10 ppm je Repeat
MINUS halten→ nach ca. 0,5 s -10 ppm je Repeat
Repeat      → ca. 4 Schritte pro Sekunde
```

Beispiel: Von `+61 ppm` auf ungefähr `+201 ppm` kann die Taste gehalten werden, bis der Zielbereich erreicht ist. Anschließend lässt sich der Wert mit kurzen Tastendrücken wieder in `1-ppm`-Schritten exakt einstellen. An den Grenzen `-999` und `+999 ppm` wird nicht darüber hinausgezählt.

Die Korrektur erfolgt softwareseitig über einen Fehlerakkumulator. Der 32,768-kHz-Quarz wird dabei nicht umprogrammiert.

---

## 12. Nachtmodus

Der Nachtmodus schaltet die Anzeige im eingestellten Zeitraum dunkel. Uhr, Kalender, DST und Gangkorrektur laufen intern weiter.

Defaults:

```text
NGT = OFF
AUS = 23:00
AN  = 06:00
```

Das Zeitfenster darf über Mitternacht laufen. Sind Aus- und Einschaltzeit identisch, wird keine Nachtabschaltung angewendet.

Die Minuten-LEDs sind während der dunklen Anzeige ebenfalls aus.

---

## 13. Demo-Modus

Im Demo-Modus läuft die dargestellte Wortzeit in Fünf-Minuten-Schritten weiter. Pro realer Sekunde wird ein Anzeigeschritt ausgeführt.

Die echte interne Uhrzeit wird dabei nicht verändert. Beim Abschalten des Demo-Modus erscheint wieder die reale Uhrzeit.

`DEMO` wird nicht im EEPROM gespeichert.

---

## 14. Display-/LED-Test

Der Menüpunkt `LED` besitzt folgende Testmodi:

- alle Matrix-LEDs
- zeilenweise
- spaltenweise
- pixelweise
- nur das Wort `UHR`

Der Testschritt wird während eines aktiven Testmodus einmal pro Sekunde weitergeschaltet. Beim Verlassen des Menüs wird der LED-Test deaktiviert.

Die vier Minuten-LEDs werden vom Matrix-Test nicht als Matrixpixel behandelt.

---

## 15. EEPROM-Persistenz

Aktuelle Konfigurationsversion: `3`.

Gespeichert werden:

- `DST`
- `CAL`
- `ES IST`
- `UHR`-Modus
- Regionalmodus
- `MIN`-Modus
- `NIGHT`
- Nacht-Aus-Zeit
- Nacht-An-Zeit

Nicht persistent sind:

- `DEMO`
- `LED`-Testmodus

Der Regionalmodus, der `UHR`-Modus und der `MIN`-Modus teilen sich aus Platzgründen weiterhin ein einziges EEPROM-Byte. Für `MIN` wird ein bisher unbenutztes Bit verwendet; der EEPROM-Datensatz wächst dadurch nicht. Die gespeicherte Bitbelegung bleibt unverändert: `00` bedeutet nun bewusst „keine Minuten-LEDs, Rundung bei 2:30“, `01` bedeutet „Restminuten-LEDs“.

Der Datensatz enthält Magic-Wert, Versionsnummer, Werteprüfung und Prüfsumme. Bei einem ungültigen Datensatz werden Defaults geladen und wieder gespeichert.

Zum Schreiben wird `eeprom_update_block()` verwendet. Aus Flash-Platzgründen erfolgt aktuell **keine zusätzliche Readback-Verifikation direkt nach dem Schreiben**.

### Defaults

| Einstellung | Default |
|---|---|
| `CAL` | `+61 ppm` |
| `DST` | `OFF` |
| `ES IST` | `ON` |
| `UHR` | `EXACT` |
| `REG` | `OST` |
| `MIN` | `00` – keine Restminuten-LEDs; Rundung bei 2:30 |
| `NIGHT` | `OFF` |
| Nacht AUS | `23:00` |
| Nacht AN | `06:00` |
| `DEMO` | `OFF`, nicht persistent |
| `LED`-Test | `OFF`, nicht persistent |

---

## 16. Display-Technik

Die Matrix besteht aus 12 Spalten und 10 Zeilen.

Ein neues Bild wird zunächst in `render[12]` aufgebaut. `publish_render()` kopiert es in einem kurzen interruptgeschützten Abschnitt in den Frontbuffer `led[12]`. Die Multiplex-ISR sieht dadurch keine halb aktualisierten 16-Bit-Spaltenwerte.

Wörter der Frontplatte werden über die gemeinsame Funktion `set_word(start, length, row_mask)` in `render[]` eingetragen. Dadurch werden die Wortpositionen kompakt beschrieben und der Flashbedarf bleibt deutlich kleiner als bei vollständig expandierten Makros für jede einzelne LED-Spalte.

Timer1 übernimmt das schnelle Matrix-Multiplexing. Timer2 läuft asynchron am 32,768-kHz-Uhrenquarz und liefert den Sekundentakt.

---

## 17. Projektbaum

Die aktive V2-Firmware liegt direkt im Repository-Hauptverzeichnis:

```text
Wordclock/
├── Readme.md
├── Makefile                   AVR-Build für ATmega8
├── main.c                     AVR-Integration, Pins, ISR, Rendering
├── wordclock_logic.c/.h       Wortzeit und Regionalmodi
├── clock_core.c/.h            Uhr, Kalender, DST, ppm-Korrektur
├── menu.c/.h                  Menüzustandsmaschine
├── button_input.c/.h          Entprellung, Kurz-/Langdruck und Auto-Repeat
├── display_control.c/.h       Nachtmodus, Demo, UHR-Sichtbarkeit
├── config_eeprom.c/.h         Defaults und EEPROM-Persistenz
├── wordclock_settings.h       gemeinsame Einstellungs-Enums
├── std_c.h                    gemeinsame Basistypen
│
├── tests/
│   ├── test_wordclock_logic.c
│   ├── test_clock_core.c
│   ├── test_menu.c
│   ├── test_display_control.c
│   └── test_button_input.c
│
├── Layout/                    Frontplatten- und Layoutdateien, u. a. UHR.pdf
├── Archiv/                    historische Wordclock-Versionen und Altdateien
│
└── .github/
    └── workflows/
        └── avr-build.yml      Host-Tests + AVR-Build + Artefakt
```

### Laufzeit-Abhängigkeiten

```text
32,768-kHz-Quarz
       │
       ▼
    Timer2 ──────────────► clock_core
                              │
                              ├──► Datum / DST / ppm
                              │
Taster ─► button_input ─► menu
                              │
                              ▼
                        Einstellungen
                              │
                              ├──► config_eeprom
                              │
                              ▼
                       wordclock_logic
                              │
                              ▼
                           render
                              │
                              ▼
                       Frontbuffer led[]
                              │
                              ▼
                           Timer1
                              │
                              ▼
                      4094 + LED-Matrix
```

---

## 18. Tests und CI

Fünf Host-Testgruppen laufen auf jedem CI-Build:

1. Wortzeitlogik
2. Uhr-/Kalenderkern
3. Menü
4. Displaysteuerung
5. Tasterauswertung

Geprüft werden unter anderem Tagesgrenzen, Schaltjahre, DST-Wechsel, ppm-Korrektur, EIN/EINS, Regionalmodi einschließlich Rhein-Ruhr-`:20`/`:40`, Menü-Wraparound einschließlich `MIN`/`LED`, Nachtmodus sowie Tasterentprellung und Auto-Repeat.

Die Tastertests prüfen dabei insbesondere, dass ein kurzer Druck genau einen Schritt auslöst, Auto-Repeat erst nach der Halteverzögerung startet und anschließend ungefähr vier Ereignisse pro Sekunde erzeugt. Normale und gehaltene `PLUS`-/`MINUS`-Ereignisse werden getrennt behandelt, damit `CAL` beim Halten in 10-ppm-Schritten beschleunigt werden kann.

Anschließend baut GitHub Actions die AVR-Firmware für `atmega8`. Bei Erfolg werden `main.hex` und `main.eep` als Artefakt `wordclock-atmega8` bereitgestellt.

Der aktuelle Root-Aufbau wurde vollständig durch GitHub Actions geprüft: alle fünf Host-Testgruppen, AVR-Build und Artefakt-Upload waren erfolgreich. Der aktuelle Programmverbrauch beträgt **6262 Byte Flash bei 262 Byte RAM und 14 Byte EEPROM**.

---

## 19. Lokaler Build und Flashen

Der Build wird direkt im Repository-Hauptverzeichnis ausgeführt:

```sh
make clean
make
```

Dabei entstehen unter anderem:

```text
main.hex
main.eep
```

Für die normale Aktualisierung der Uhr wird nur das Flash-HEX benötigt:

```text
main.hex
```

Die Uhr wird per USBasp programmiert. Bei normalen Firmwareupdates werden nur
`main.hex` in den Flash geschrieben und **keine Fuses oder Lockbits verändert**.
Wichtig: AVRDUDE führt beim Schreiben des Flashs auf dem ATmega8 normalerweise
automatisch einen Chip-Erase aus (auch wenn die Option `-e` nicht explizit
gesetzt ist). Ohne aktivierte `EESAVE`-Fuse wird dabei auch der EEPROM gelöscht.
Danach lädt die Firmware die Standardkonfiguration, etwa `CAL = +61 ppm`.

### Fuse-Werte der vorhandenen Wordclock (ATmega8, USBasp)

Die folgenden Ist-Werte wurden am **27.10.2026** mit AVRDUDESS 2.20 aus
**diesem konkreten ATmega8** ausgelesen. Die Soll-Werte dienen dazu, die
EEPROM-Einstellungen (`CAL`, `DST` usw.) bei späteren Firmware-Updates
zu bewahren. Sie sind **keine allgemeinen Standard-Fuses** für beliebige
ATmega8-Schaltungen.

| Feld in AVRDUDESS | Ausgelesen | Gewünschter Wert | Erklärung |
|---|---|---|---|
| `L` (Low Fuse) | `0xE4` | **`0xE4`** | Takteinstellungen unverändert lassen |
| `H` (High Fuse) | `0xC9` | **`0xC1`** | Nur `EESAVE` (Bit 3) aktivieren |
| `E` (Extended Fuse) | leer | – | ATmega8 hat kein Extended-Fuse-Byte |
| `LB` (Lockbits) | `0xFF` | **`0xFF`** | Unverändert lassen |

Beim ATmega8 sind Fuse-Bits **aktiv-low**: `0` bedeutet „programmiert“.
`EESAVE` liegt im High-Fuse-Byte auf **Bit 3** (Maske `0x08`).
`0xC9 → 0xC1` ändert ausschließlich dieses Bit von `1` auf `0`.
Damit bleibt der EEPROM auch bei einem Chip-Erase erhalten. **Ob die
Änderung am Gerät bereits vorgenommen wurde, muss durch erneutes Auslesen
geprüft werden**; die Tabelle dokumentiert zunächst den ausgelesenen Ist-
und den vorgesehenen Soll-Zustand.

**Einmalige Einrichtung mit AVRDUDESS:**

1. `Programmer = usbasp`, `MCU = ATmega8` auswählen und mit dem oberen
   **Read** im Bereich „Fuses & lock bits“ die Fuses auslesen.
2. Die ausgelesenen Werte notieren. **Nur wenn** `L = 0xE4` und
   `H = 0xC9` zum Gerät passen, die High-Fuse **`H` auf `0xC1`**
   ändern. `L` und `LB` nicht verändern.
3. Die geänderte Fuse über den oberen **Write**-Button schreiben. Danach
   erneut **Read** ausführen und `H = 0xC1` kontrollieren. Die
   Controller-Fuse-Einstellung vor dem nächsten Flash-Vorgang durch
   Neustart wirksam werden lassen.
4. Bei späteren Updates ausschließlich die Firmware `main.hex` ins
   **Flash**-Feld laden und den zugehörigen **Go**-Button nutzen.
   Die EEPROM-Schreibfunktion, `Set lock` und zusätzliche Fuse-
   Schreibvorgänge für normale Updates nicht verwenden.

**Sicherheitsregeln:** Falls andere Fuse-Werte ausgelesen werden, `0xC1`
nicht blind schreiben. Falsche Clock-, Reset- oder SPI-Fuses können den
ISP-Zugriff verhindern. Die Option `Disable flash erase (-D)` ist **kein**
Ersatz für `EESAVE` und kann das Firmware-Update beschädigen. Eine
EEPROM-Sicherung vor Änderungen ist empfehlenswert:

```sh
avrdude -c usbasp -p m8 -U eeprom:r:backup.eep:i
```

Eine einmalig bereits gelöschte `CAL`-Einstellung stellt `EESAVE` nicht
wieder her; sie muss neu eingestellt werden. Auch mit aktivierter
`EESAVE`-Fuse lässt sich der EEPROM durch explizites Beschreiben oder
Löschen weiterhin verändern.

Referenz: [Microchip, ATmega8A Fuse Bits](https://onlinedocs.microchip.com/oxy/GUID-80B1922D-872B-40C8-A8A5-0CBE009FD908-en-US-3/GUID-047B8FDD-0A0F-47B2-920E-2F1D219E8F23.html)
und [AVRDUDE-Dokumentation](https://github.com/avrdudes/avrdude/blob/main/src/avrdude.1).
Vor Änderungen am konkreten Controller bitte Werte und Quellen verifizieren.

---

## 20. Repository-Workflow

- `main` enthält die aktuelle Wordclock-V2-Firmware.
- Pull Request `#1` integrierte die V2-Struktur in `main`.
- Pull Request `#2` ergänzte die Rhein-Ruhr-`ZWANZIG`-Logik und die speichersparende Wortdarstellung.
- Pull Request `#3` ergänzte Auto-Repeat für `PLUS` und `MINUS`.
- Pull Request `#4` reduzierte den Auto-Repeat auf ungefähr 4 Schritte pro Sekunde für eine kontrollierbare Bedienung.
- Pull Request `#5` ergänzte getrennte Repeat-Ereignisse und beschleunigt `CAL` beim Halten auf 10-ppm-Schritte.
- Die aktive Firmware liegt direkt im Repository-Hauptverzeichnis.
- Historische Versionen und nicht mehr aktive Projektdateien liegen unter `Archiv/`.
- Frontplatten- und Layoutdateien liegen unter `Layout/`.

Generierte Dateien wie `.o`, `.elf`, `.hex`, `.eep` und `.d` werden nicht als normale Quellartefakte versioniert. Die fertigen HEX-/EEP-Dateien kommen aus GitHub Actions oder entstehen beim lokalen Build.

---

## 21. Noch praktisch zu prüfen

Softwareseitig sind die wesentlichen V2-Funktionen integriert. Auf der realen Uhr sollten insbesondere noch praktisch geprüft werden:

- Verdrahtung und Helligkeit der vier Minuten-LEDs
- USBasp-Programmierung mit LED 4 an `PB5/SCK`
- alle Regionalmodi auf der echten Frontplatte
- insbesondere `ZWANZIG NACH` bei :20 und `ZWANZIG VOR` bei :40 im `RUH`-Modus
- Menülesbarkeit und 3×5-Schrift auf der realen Matrix
- Auto-Repeat-Geschwindigkeit bei Uhrzeit/Datum sowie 10-ppm-Schritte bei gehaltenem Taster im `CAL`-Menü
- Nachtmodus und LED-Test auf der Hardware
- Langzeit-Gangabweichung mit dem aktuellen `+61 ppm`-Default

---

## 22. Grundprinzip

Die interne Uhrzeit ist die Quelle der Wahrheit.

Anzeigeoptionen wie `ES IST`, `UHR`, Regionalmodus, Demo oder Nachtmodus verändern die interne Zeit nicht. Sie bestimmen ausschließlich, wie die vorhandene Zeit dargestellt wird.
