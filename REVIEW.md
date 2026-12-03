# Code-Review Parksystem

Modul 450, Aufgabe «Codeverbesserungen». Reviewt wurde der Stand des Branches
`testdoubles` (Commit `31e643b`), Datei für Datei. Zeilennummern beziehen sich auf diesen
Stand.

Ziel: besser lesbarer, verständlicher und wartbarer Code, **ohne das Verhalten zu ändern**.

Priorität: **H** = hoch (erschwert das Verstehen deutlich), **M** = mittel, **N** = niedrig.

## Findings

| Nr. | Datei | Zeile | Problem | Vorschlag | Prio | Status |
|-----|-------|-------|---------|-----------|:----:|--------|
| F-01 | `kasse/kasse.ino` | 93–117 | `loop()` macht vier Dinge: Webserver, mDNS, Hinweis im seriellen Monitor und WLAN-Überwachung mit drei verschachtelten `if`/`else if` und zwei `static`-Variablen. | WLAN-Überwachung in eigene Funktion `wlanUeberwachen()` auslagern, `loop()` liest sich dann wie ein Inhaltsverzeichnis. | H | offen |
| F-02 | `kasse/kasse.ino` | 103, 110, 111 | Magic Numbers `5000` und `30000`; die `30` steht zusätzlich als Text in der Meldung und kann auseinanderlaufen. | Konstanten `WLAN_PRUEFINTERVALL_MS`, `WLAN_NEU_VERBINDEN_NACH_MS` in `config.h`, Meldung daraus erzeugen. | H | offen |
| F-03 | `schranken/schranken.ino` | 49 | Magic Number `10000`: Wartezeit, bevor nach einem Fehler die Kasse wieder gefragt wird. Ohne Kommentar nicht verständlich. | Konstante `KASSE_PAUSE_NACH_FEHLER_MS` in `config.h`. | H | offen |
| F-04 | `schranken/servo_schranke.h` | 22–23 | Magic Numbers `1000000.0f` und `20000 - 1`: PWM-Takt 1 MHz (1 Tick = 1 µs) und Servo-Periode 20 ms (50 Hz). | Konstanten `PWM_TAKT_HZ` und `SERVO_PERIODE_US`. | M | offen |
| F-05 | `kasse/kasse.ino`, `schranken/schranken.ino` | 59 / 87 | Subnetzmaske `IPAddress(255, 255, 255, 0)` direkt im Code, die übrigen Adressen stehen in `config.h`. | `SUBNET_MASK` in beide `config.h`. | M | offen |
| F-06 | `kasse/kasse.ino`, `schranken/schranken.ino` | 63, 72 / 90, 98, 100, 106 | Weitere Magic Numbers: Baudrate `115200`, Wartezeiten `500`, `1000` beim Verbinden und im Selbsttest. | Konstanten in `config.h` (`SERIAL_BAUD`, `WLAN_WARTEN_MS`, `SELBSTTEST_SCHRITT_MS` …). | M | offen |
| F-07 | `schranken/http_kasse.h` | 57 | `return -1000 - code;` kodiert «Antwort ist kein JSON» als Zahl, nur durch den Kommentar in Zeile 37–38 erklärt. | Benannte Konstante `FEHLER_KEIN_JSON`. | M | offen |
| F-08 | `schranken/http_kasse.h` | 37–59 | `anfrage(path, const String* form, body)`: Ein `nullptr` als `form` bedeutet GET, sonst POST. Flag-Parameter, den der Aufrufer (`schranken.ino:54`) nur mit Kommentar versteht. | Zwei sprechende Methoden `get(path, body)` und `post(path, form, body)`, gemeinsamer Teil privat. | M | offen |
| F-09 | `schranken/schranken.ino` | 16–22 | Irreführende, gemischtsprachige Namen: `entryServo` ist eine `Schranke`, `entryBarrier` (engl. Schranke) ist aber die *Durchfahrt*-Logik. | `einfahrtsSchranke` / `ausfahrtsSchranke` für die Servos, `einfahrt` / `ausfahrt` für die Logik. | H | offen |
| F-10 | `kasse/parkhaus.h` | 52–154 | Abgekürzte Variablennamen `kz`, `e`, `f`, `j`, `msg`, `roh`. | Sprechende Namen `kennzeichen`, `fehler`, `fahrzeug`, `json`, `meldung`. | H | offen |
| F-11 | `kasse/parkhaus.h` | 73, 110, 123, 130, 153 | `"\"vehicle\":" + fahrzeugJson(...)` fünfmal dupliziert. | Hilfsfunktion `fahrzeugFeld(fahrzeug)`. | M | offen |
| F-12 | `kasse/parkhaus.h` | 105–109 | Verschachtelter Ternary-Operator über drei Zeilen, danach ein `if` mit derselben Bedingung; `bezahlt(*f)` wird dreimal berechnet. | `if`/`else`, Bedingung einmal in einer Variable. | H | offen |
| F-13 | `kasse/parkhaus.h` | 140–147 | Prüfung der Minuten-Eingabe inline in `testzeit()`, Magic Numbers `6` und `999999`, die zusammenpassen müssen. | Eigene Funktion `minutenLesen()`, Konstante `MAX_MINUTEN_STELLEN`. | M | offen |
| F-14 | `kasse/parkhaus.h` | 82–91 | Meldung für «nicht bezahlt» per Ternary mitten in `ausfahrt()` zusammengesetzt. | Eigene Funktion `offenMeldung()`. | N | offen |
| F-15 | `schranken/durchfahrt.h` | 35 | `a.body.find("\"ok\":true") != std::string::npos` – was die Bedingung bedeutet, muss man sich herleiten. | Hilfsfunktion `kasseErlaubt(antwort)`. | N | offen |
| F-16 | `kasse/parking_logic.h` | 17, 35 | Magic Numbers `32`, `3`, `8` (Pufferlänge, minimale/maximale Länge des Kennzeichens). | Benannte Konstanten. | M | offen |
| F-17 | `kasse/fahrzeugspeicher.h` | 8–9 | Kommentare `// Unix-Zeit`, `// bisher bezahlter Betrag` erklären, was der Name sagen sollte. | Feld `einfahrt` in `einfahrtUnixzeit` umbenennen, Kommentare entfernen. | N | offen |
| F-18 | `kasse/parkhaus.h` | 77–80, 100–103, 114–117, 135–138 | Viermal dasselbe Muster mit Out-Parametern: `std::string kz; Ergebnis e; Fahrzeug* f = bekanntesFahrzeug(eingabe, kz, e); if (f == nullptr) return e;` | Rückgabe als Struktur (`Suche { fahrzeug, kennzeichen, fehler }`). | N | offen |
| F-19 | `kasse/kasse.ino`, `schranken/schranken.ino`, beide `config.h` | 22–31 / 26–35; 97–99 / 131–133 | Duplizierter Code zwischen den beiden Sketches: `reply()`, `sendJson()`, Hinweis bei neuem seriellen Monitor, WLAN-Name, Passwort und IP-Adressen. | Gemeinsamer Code in einer Arduino-Bibliothek. | M | offen |
| F-20 | `schranken/schranken.ino` | 46–62 | `handleVehicles()` enthält Logik (Sperre nach Fehler) mit `millis()` direkt im `.ino` und ist darum nur im Systemtest prüfbar. | Eigene Klasse mit `Uhr` und `Kasse` über den Konstruktor, Unit-Test mit Doubles. | M | offen |
| F-21 | `kasse/parking_logic.h`, `kasse.ino`, `schranken.ino` | ganze Datei | Sprachmix: `normalizePlate`, `feeRappen`, `handleEntry` (Englisch) neben `Parkhaus`, `Durchfahrt`, `bezahlen` (Deutsch); JSON-Felder `plate`, `entry`. | Einheitlich Deutsch. | M | offen |
| F-22 | `kasse/parkhaus.h` | 26–33 | `Ergebnis::json()` escaped keine Anführungszeichen in `meldung`. Heute unkritisch, weil Kennzeichen normalisiert sind. | Escaping ergänzen. | N | offen |
| F-23 | `kasse/array_speicher.h` | 41–44 | `leeren()` steht im Produktivcode, wird aber nur vom Systemtest benutzt. | Im Systemtest stattdessen ein neues Objekt erzeugen. | N | offen |
| F-24 | `kasse/kasse_page.h`, `schranken/schranken_page.h` | 9–50 / 56–57, 60 | CSS doppelt in beiden Seiten, IP-Adressen der anderen Seite fest im HTML. | Gemeinsames CSS, Adressen aus `config.h` einsetzen. | N | offen |

Keine Funde zu totem oder auskommentiertem Code: Die Suche nach auskommentierten
Anweisungen (`// ...;`) ergab keine Treffer.
