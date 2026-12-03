# Code-Review Parksystem

Modul 450, Aufgabe «Codeverbesserungen». Reviewt wurde der Stand des Branches
`testdoubles` (Commit `31e643b`), Datei für Datei. Zeilennummern beziehen sich auf diesen
Stand.

Ziel: besser lesbarer, verständlicher und wartbarer Code, **ohne das Verhalten zu ändern**.

Priorität: **H** = hoch (erschwert das Verstehen deutlich), **M** = mittel, **N** = niedrig.

## Findings

| Nr. | Datei | Zeile | Problem | Vorschlag | Prio | Status |
|-----|-------|-------|---------|-----------|:----:|--------|
| F-01 | `kasse/kasse.ino` | 93–117 | `loop()` macht vier Dinge: Webserver, mDNS, Hinweis im seriellen Monitor und WLAN-Überwachung mit drei verschachtelten `if`/`else if` und zwei `static`-Variablen. | WLAN-Überwachung in eigene Funktion `wlanUeberwachen()` auslagern, `loop()` liest sich dann wie ein Inhaltsverzeichnis. | H | umgesetzt (`a4d6713`, `eab7f1c`) |
| F-02 | `kasse/kasse.ino` | 103, 110, 111 | Magic Numbers `5000` und `30000`; die `30` steht zusätzlich als Text in der Meldung und kann auseinanderlaufen. | Konstanten `WLAN_PRUEFINTERVALL_MS`, `WLAN_NEU_VERBINDEN_NACH_MS` in `config.h`, Meldung daraus erzeugen. | H | umgesetzt (`a4d6713`) |
| F-03 | `schranken/schranken.ino` | 49 | Magic Number `10000`: Wartezeit, bevor nach einem Fehler die Kasse wieder gefragt wird. Ohne Kommentar nicht verständlich. | Konstante `KASSE_PAUSE_NACH_FEHLER_MS` in `config.h`. | H | umgesetzt (`35ed982`) |
| F-04 | `schranken/servo_schranke.h` | 22–23 | Magic Numbers `1000000.0f` und `20000 - 1`: PWM-Takt 1 MHz (1 Tick = 1 µs) und Servo-Periode 20 ms (50 Hz). | Konstanten `PWM_TAKT_HZ` und `SERVO_PERIODE_US`. | M | umgesetzt (`35ed982`) |
| F-05 | `kasse/kasse.ino`, `schranken/schranken.ino` | 59 / 87 | Subnetzmaske `IPAddress(255, 255, 255, 0)` direkt im Code, die übrigen Adressen stehen in `config.h`. | `SUBNET_MASK` in beide `config.h`. | M | umgesetzt (`35ed982`, `a1c58cb`) |
| F-06 | `kasse/kasse.ino`, `schranken/schranken.ino` | 63, 72 / 90, 98, 100, 106 | Weitere Magic Numbers: Baudrate `115200`, Wartezeiten `500`, `1000` beim Verbinden und im Selbsttest. | Konstanten in `config.h` (`SERIAL_BAUD`, `WLAN_WARTEN_MS`, `SELBSTTEST_SCHRITT_MS` …). | M | umgesetzt (`35ed982`, `a1c58cb`) |
| F-07 | `schranken/http_kasse.h` | 57 | `return -1000 - code;` kodiert «Antwort ist kein JSON» als Zahl, nur durch den Kommentar in Zeile 37–38 erklärt. | Benannte Konstante `FEHLER_KEIN_JSON`. | M | umgesetzt (`daa8981`) |
| F-08 | `schranken/http_kasse.h` | 37–59 | `anfrage(path, const String* form, body)`: Ein `nullptr` als `form` bedeutet GET, sonst POST. Flag-Parameter, den der Aufrufer (`schranken.ino:54`) nur mit Kommentar versteht. | Zwei sprechende Methoden `get(path, body)` und `post(path, form, body)`, gemeinsamer Teil privat. | M | umgesetzt (`daa8981`) |
| F-09 | `schranken/schranken.ino` | 16–22 | Irreführende, gemischtsprachige Namen: `entryServo` ist eine `Schranke`, `entryBarrier` (engl. Schranke) ist aber die *Durchfahrt*-Logik. | `einfahrtsSchranke` / `ausfahrtsSchranke` für die Servos, `einfahrt` / `ausfahrt` für die Logik. | H | umgesetzt (`65c19f6`) |
| F-10 | `kasse/parkhaus.h` | 52–154 | Abgekürzte Variablennamen `kz`, `e`, `f`, `j`, `msg`, `roh`. | Sprechende Namen `kennzeichen`, `fehler`, `fahrzeug`, `json`, `meldung`. | H | umgesetzt (`a127e24`) |
| F-11 | `kasse/parkhaus.h` | 73, 110, 123, 130, 153 | `"\"vehicle\":" + fahrzeugJson(...)` fünfmal dupliziert. | Hilfsfunktion `fahrzeugFeld(fahrzeug)`. | M | umgesetzt (`48fe40d`) |
| F-12 | `kasse/parkhaus.h` | 105–109 | Verschachtelter Ternary-Operator über drei Zeilen, danach ein `if` mit derselben Bedingung; `bezahlt(*f)` wird dreimal berechnet. | `if`/`else`, Bedingung einmal in einer Variable. | H | umgesetzt (`a44b813`, Tests `d757a43`) |
| F-13 | `kasse/parkhaus.h` | 140–147 | Prüfung der Minuten-Eingabe inline in `testzeit()`, Magic Numbers `6` und `999999`, die zusammenpassen müssen. | Eigene Funktion `minutenLesen()`, Konstante `MAX_MINUTEN_STELLEN`. | M | umgesetzt (`625d4b5`) |
| F-14 | `kasse/parkhaus.h` | 82–91 | Meldung für «nicht bezahlt» per Ternary mitten in `ausfahrt()` zusammengesetzt. | Eigene Funktion `offenMeldung()`. | N | umgesetzt (`aa6bdf9`) |
| F-15 | `schranken/durchfahrt.h` | 35 | `a.body.find("\"ok\":true") != std::string::npos` – was die Bedingung bedeutet, muss man sich herleiten. | Hilfsfunktion `kasseErlaubt(antwort)`. | N | umgesetzt (`c582354`) |
| F-16 | `kasse/parking_logic.h` | 17, 35 | Magic Numbers `32`, `3`, `8` (Pufferlänge, minimale/maximale Länge des Kennzeichens). | Benannte Konstanten. | M | umgesetzt (`4249921`) |
| F-17 | `kasse/fahrzeugspeicher.h` | 8–9 | Kommentare `// Unix-Zeit`, `// bisher bezahlter Betrag` erklären, was der Name sagen sollte. | Feld `einfahrt` in `einfahrtUnixzeit` umbenennen, Kommentare entfernen. | N | umgesetzt (`7326860`) |
| F-18 | `kasse/parkhaus.h` | 77–80, 100–103, 114–117, 135–138 | Viermal dasselbe Muster mit Out-Parametern: `std::string kz; Ergebnis e; Fahrzeug* f = bekanntesFahrzeug(eingabe, kz, e); if (f == nullptr) return e;` | Rückgabe als Struktur (`Suche { fahrzeug, kennzeichen, fehler }`). | N | nicht umgesetzt, siehe unten |
| F-19 | `kasse/kasse.ino`, `schranken/schranken.ino`, beide `config.h` | 22–31 / 26–35; 97–99 / 131–133 | Duplizierter Code zwischen den beiden Sketches: `reply()`, `sendJson()`, Hinweis bei neuem seriellen Monitor, WLAN-Name, Passwort und IP-Adressen. | Gemeinsamer Code in einer Arduino-Bibliothek. | M | nicht umgesetzt, siehe unten |
| F-20 | `schranken/schranken.ino` | 46–62 | `handleVehicles()` enthält Logik (Sperre nach Fehler) mit `millis()` direkt im `.ino` und ist darum nur im Systemtest prüfbar. | Eigene Klasse mit `Uhr` und `Kasse` über den Konstruktor, Unit-Test mit Doubles. | M | nicht umgesetzt, siehe unten |
| F-21 | `kasse/parking_logic.h`, `kasse.ino`, `schranken.ino` | ganze Datei | Sprachmix: `normalizePlate`, `feeRappen`, `handleEntry` (Englisch) neben `Parkhaus`, `Durchfahrt`, `bezahlen` (Deutsch); JSON-Felder `plate`, `entry`. | Einheitlich Deutsch. | M | nicht umgesetzt, siehe unten |
| F-22 | `kasse/parkhaus.h` | 26–33 | `Ergebnis::json()` escaped keine Anführungszeichen in `meldung`. Heute unkritisch, weil Kennzeichen normalisiert sind. | Escaping ergänzen. | N | nicht umgesetzt, siehe unten |
| F-23 | `kasse/array_speicher.h` | 41–44 | `leeren()` steht im Produktivcode, wird aber nur vom Systemtest benutzt. | Im Systemtest stattdessen ein neues Objekt erzeugen. | N | nicht umgesetzt, siehe unten |
| F-24 | `kasse/kasse_page.h`, `schranken/schranken_page.h` | 9–50 / 56–57, 60 | CSS doppelt in beiden Seiten, IP-Adressen der anderen Seite fest im HTML. | Gemeinsames CSS, Adressen aus `config.h` einsetzen. | N | nicht umgesetzt, siehe unten |

Keine Funde zu totem oder auskommentiertem Code: Die Suche nach auskommentierten
Anweisungen (`// ...;`) ergab keine Treffer.

## Nicht umgesetzte Findings und warum

| Nr. | Begründung |
|-----|------------|
| F-18 | Out-Parameter-Muster in `parkhaus.h`. Nach F-10 bis F-14 sind die vier Methoden kurz und lesbar. Eine neue Struktur hätte alle öffentlichen Methoden gleichzeitig verändert, der Gewinn war uns für das Risiko zu klein. |
| F-19 | Gemeinsamer Code beider Picos. Die Arduino IDE kompiliert nur Dateien im Sketch-Ordner, ein `#include "../gemeinsam/..."` funktioniert dort nicht. Eine eigene Arduino-Bibliothek müsste jede Person zuerst installieren, das ändert die Inbetriebnahme im README. Darum bewusst beibehalten, aber vereinheitlicht: Beide `loop()` sind jetzt gleich aufgebaut (F-01). |
| F-20 | Logik in `handleVehicles()`. Eine neue Klasse mit eigenen Tests ist ein Umbau des Designs, kein kleiner Refactoring-Schritt. Den unverständlichsten Teil, die Zahl `10000`, haben wir mit F-03 benannt. Kandidat für die nächste Iteration. |
| F-21 | Sprachmix Deutsch/Englisch. Die JSON-Felder (`plate`, `entry`, `paid` …) und Routen (`/api/entry`) sind die Schnittstelle zwischen den beiden Picos und den Webseiten. Umbenennen würde das Verhalten nach aussen ändern. `parking_logic.h` ist ein in sich einheitliches, englisches Modul mit eigenem Test. Wir haben nur die irreführenden Namen geändert (F-09) und neue Namen auf Deutsch gewählt. |
| F-22 | Fehlendes Escaping in `Ergebnis::json()`. Das ist ein Bugfix, also eine Verhaltensänderung, und gehört nicht in ein Refactoring. Heute nicht auslösbar, weil Kennzeichen normalisiert sind und alle Meldungen fest im Code stehen. |
| F-23 | `ArraySpeicher::leeren()` wird vom Systemtest für TF-30 (Stromausfall) gebraucht. Der Systemtest bindet die `.ino` unverändert ein, das globale Objekt lässt sich dort nicht neu erzeugen. Die Methode ist als «nur für den Systemtest» kommentiert. |
| F-24 | Doppeltes CSS in den Webseiten. Gleicher Grund wie F-19 (getrennte Sketch-Ordner). Die Seiten sind Raw-Strings im C++-Code, Änderungen daran prüft kein Unit-Test. Niedrige Priorität. |

## Vorgehen

- Branch `refactoring` ab `testdoubles`, ein Commit pro Refactoring, Commit-Message nennt
  die Finding-Nummer.
- Nach **jedem** Schritt:
  - `make test`: Unit-Tests (`test_logic`, `test_kasse`, `test_schranken`) und Systemtest
    TF-01 bis TF-32 aus dem Testkonzept als Regressionstest.
  - `make firmware`: beide Sketches mit `arduino-cli` für den Pico W kompiliert, damit
    auch die Teile geprüft sind, die nur auf der Hardware laufen (`servo_schranke.h`,
    `http_kasse.h`, WLAN in den `.ino`).
- Vor F-12 bis F-14 fehlten Tests, welche die genauen Meldungstexte von `gebuehr()`,
  `ausfahrt()` (Nachzahlung) und `testzeit()` prüfen. Wir haben drei
  Charakterisierungstests ergänzt (`d757a43`) und sie zusätzlich gegen den alten Stand
  `testdoubles` laufen lassen: dort ebenfalls grün.
- Am Schluss: Ausgabe des Systemtests (Beobachtungen zu TF-01 bis TF-32) vom alten und
  vom neuen Stand verglichen, Zeitstempel ausgeblendet: **identisch**.

| Stand | test_logic | test_kasse | test_schranken | Systemtest | Firmware |
|-------|:----------:|:----------:|:--------------:|:----------:|:--------:|
| vorher (`testdoubles`) | bestanden | 34/34 | 17/17 | 33/33 | kompiliert |
| nachher (`refactoring`) | bestanden | 37/37 | 17/17 | 33/33 | kompiliert |

## Reflexion

**Was hat das Refactoring erleichtert?**

- Die Trennung von Logik und Hardware aus der Aufgabe Test Doubles. `parkhaus.h` und
  `durchfahrt.h` haben Unit-Tests, die in unter einer Sekunde laufen. Damit konnten wir
  nach jedem kleinen Schritt sofort prüfen.
- Der Systemtest führt die echten `.ino`-Dateien gegen eine Arduino-Attrappe aus. Er hat
  auch die Umbenennungen in `schranken.ino` abgedeckt, für die es keinen Unit-Test gibt.
- `make firmware` mit `arduino-cli` zeigt Fehler in Hardware-Code (PWM, HTTP), den kein
  Test auf dem Notebook ausführt.

**Was hat es erschwert?**

- Fehlende Tests für Meldungstexte: Ohne die Charakterisierungstests hätte eine
  vertauschte Meldung in `gebuehr()` alle Tests bestanden. Diese Tests hätten wir vor
  F-12 schreiben sollen statt danach.
- Hardwareabhängigkeit: Ob Servo, LED und WLAN-Neuverbindung nach F-01 bis F-06 auf dem
  Pico gleich laufen, zeigt nur ein kurzer Durchlauf auf der Hardware (Anhang B des
  Testprotokolls). Die Attrappe simuliert z.B. keinen echten WLAN-Abbruch.
- Die Arduino-Struktur (ein Ordner pro Sketch) verhindert gemeinsamen Code zwischen den
  beiden Picos (F-19, F-24).
- Der Systemtest greift direkt auf globale Variablen der Sketches zu
  (damals `schranken::entryBarrier`). Umbenennungen in der Firmware mussten deshalb auch im Test
  nachgeführt werden.
