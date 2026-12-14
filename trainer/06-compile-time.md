# 06-compile-time — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/06-compile-time/README.md`](../examples/06-compile-time/README.md)
und [`exercises/06-compile-time/task.md`](../exercises/06-compile-time/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, `after` und `solution`
warnungsfrei und mit der angegebenen Ausgabe; die Lösung der Übung
zusätzlich mit `-std=c++11`. Jede als Kommentar eingetragene Fehlerzeile
einzeln einkommentiert. Über CMake mit dem Preset `mingw-release` (unter
Linux mit dem System-GCC) gebaut. Nicht geprüft: MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 06 ist der zweite Block an Tag 3. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| a-macros-constexpr | 20 |
| b-silent-conversions | 20 |
| c-generic-buffer | 25 |
| Übung 06 mit Nachbesprechung | 40 |
| `std::forward` (nur wenn gefragt oder Zeit ist) | 15 |
| Diskussion | 15 |

Knapp zwei Stunden. Der Block trifft auf zwei Gruppen: Wer Hersteller-Header
mit Makros gewohnt ist, sieht a und die Übung sofort. Wer Templates
ablehnt, braucht c, und zwar langsam.

Abgrenzung: `enum class` als Typsicherheit war 04. Hier ist es der Ersatz
für `#define`-Konstanten. Ein Satz Rückverweis reicht.

## Beispiel a-macros-constexpr

**Frage: Welcher der drei Fehler wäre im Review aufgefallen, und wo hätte
man suchen müssen?**

Antwort, erwartbar: keiner, oder `MAX` mit Glück. Gesucht werden müsste an
der Definition des Makros, nicht an der Stelle, an der der Fehler
auftritt. `2 * FRAME_SIZE` sieht an der Aufrufstelle richtig aus, und
`FRAME_SIZE` sieht an der Definition richtig aus. Falsch ist erst die
Kombination, die nur der Präprozessor sieht.

Was zu besprechen ist:

- `SQUARE(i++)` ist undefined behavior (zwei nicht sequenzierte
  Änderungen an `i`). Die 12 ist zufällig. GCC warnt mit `-Wall`
  (`-Wsequence-point`), aber `before` baut ohne Warnstufe, und genau so
  kommt so etwas durch. Überleitung zu 08.
- `constexpr` (C++11) bei Variablen: Wert steht zur Compilezeit fest, Typ
  ist festgelegt, Gültigkeitsbereich wie jede Variable, im Debugger
  sichtbar. Für einfache Konstanten reicht auch `const` im Namensraum, aber
  `constexpr` garantiert, dass es eine Compilezeitkonstante ist.
- `static_assert(frame_size == 64, ...)`: Die Annahme „ein Frame passt in
  einen DMA-Block“ stand vorher im Kopf oder im Kommentar. Jetzt bricht die
  Übersetzung ab, wenn sie nicht mehr stimmt.
- Die Klammerregel für Makros (jedes Argument und das Ganze klammern) kennt
  jeder. Sie hilft gegen den ersten Fehler, nicht gegen den zweiten und
  dritten. Doppelte Auswertung ist mit Makros nicht zu beheben.

## Beispiel b-silent-conversions

**Frage: `auto` hat hier einen Fehler verhindert. Wo würde `auto` einen
verstecken?**

Antwort, Beispiele:

- `auto n = v.size(); for (auto i = n - 1; i >= 0; --i)` ist eine
  Endlosschleife, weil `i` unsigned ist. Ohne `auto` hätte man `int`
  geschrieben und wäre bei großen `n` ins andere Problem gelaufen.
- `auto ratio = count / total;` mit zwei `int` ist eine Ganzzahldivision.
  `auto` übernimmt den Typ, auch wenn er falsch ist.
- `auto b = flags[3];` bei `std::vector<bool>` ist ein Proxy-Objekt, das auf
  den `vector` zeigt, kein `bool`.
- `auto s = "text";` ist `const char*`, kein `std::string`.

Was zu besprechen ist:

- Die Regel „integral promotion“: Arithmetik mit Typen kleiner als `int`
  findet in `int` statt. `uint8_t + uint16_t` ist ein `int`, und erst die
  Zuweisung an `uint16_t` schneidet ab. `auto` behält den `int`.
- `{}`-Initialisierung (C++11) verbietet Verengung. GCC: Fehler bei
  Konstanten, Warnung bei Laufzeitwerten (`-Wnarrowing`, standardmäßig an),
  beides geprüft. MSVC meldet nach meinem Kenntnisstand C2397 als Fehler,
  nicht geprüft.
- Vorzeichen: `-Wsign-compare` ist bei GCC in `-Wall` für C++ enthalten.
  `before` baut ohne Warnstufe, mit `-Wall` hätte GCC gewarnt. Das ist der
  Hinweis auf 08: Warnstufen sind kein Luxus.
- `0.29 * 100`: Gleitkomma ist nicht der Punkt dieses Beispiels, aber der
  Fehler ist echt und kommt bei Prozentwerten ständig vor.
- C++20 hat `std::cmp_less` für Vergleiche über Vorzeichengrenzen. Nur
  erwähnen, wenn gefragt.

## Beispiel c-generic-buffer

**Frage: Wie viel Code erzeugt der Compiler für die beiden Instanzen,
verglichen mit der `void*`-Fassung?**

Antwort, gemessen mit GCC 13.3, `-O2`, `size`, Abschnitt `text`:
`void*`-Klasse 1458 Bytes, Template-Fassung 1536 Bytes. (Die frühere
`void*`-Fassung mit freien C-Funktionen hatte 2167 Bytes, gemessen vor der
Umstellung auf C++98-Stil.) Die Zahlen sind für dieses kleine Programm
wenig aussagekräftig, weil `main` nur `push` und `pop` je einmal benutzt
und der Compiler alles einbettet. Dass die Template-Fassung hier etwas
größer ist, sollte man nicht verschweigen: Wer nachmisst, sieht es. Die ehrliche
Aussage: Jede Instanz ist eigener Code, aber er ist klein und
typspezifisch (Zuweisung statt `memcpy` mit Laufzeitgröße). Bei vielen
Instanzen mit großen Funktionen kann ein Template mehr Code erzeugen als
eine `void*`-Fassung. Nachmessen, nicht glauben, in beide Richtungen.

Was zu besprechen ist:

- Was die Teilnehmer an `RingBuffer` lesen können müssen: `template
  <typename T, std::size_t N>` heißt „ein Bauplan, der für jeden Typ `T` und
  jede Zahl `N` eine eigene Klasse ergibt“. `RingBuffer<std::int16_t, 8>`
  ist so eine Klasse. Mehr Template-Wissen braucht das Beispiel nicht.
- `N` ist ein Wert zur Compilezeit. Deshalb kann der Speicher ein
  `std::array<T, N>` im Objekt sein, ohne Heap. Das ist für die
  Teilnehmer ohne dynamische Allokation der wichtigste Punkt.
- `static_assert(N > 0, ...)` im Template: Die Prüfung läuft für jede
  Instanz.
- `std::optional<T> pop()` (C++17): Unter C++14 ginge `bool pop(T& out)`.
  Das ist ein Out-Parameter, und das darf man hier ruhig sagen: Wo das
  Werkzeug fehlt, ist der Out-Parameter die ehrliche Lösung, solange er
  vollständig geschrieben wird.
- Fehlermeldungen bei Templates: `raw.push(s)` gibt bei GCC 13 eine
  einzeilige, verständliche Meldung („cannot convert 'const Sample' to
  'const short int&'“). Die gefürchteten Seitenmeldungen kommen aus
  Bibliotheken mit tiefer Verschachtelung, nicht aus Code wie diesem.

## Übung 06

**Schritt 1, von Hand gerechnet:**

- CR-Wort: `UART_CR / 4` wird zu `0x40011000 + 0x0C / 4`, also
  `0x40011003`. Gemeint war `(0x40011000 + 0x0C) / 4 = 0x10004403`.
- Teiler: `BAUD_DIV(F_CPU, 115200 * OVERSAMPLE)` wird zu
  `48000000 / 115200 * 2 = 832`. Gemeint war `48000000 / 230400 = 208`.
- Timeout: `TIMEOUT_CYCLES(fast + 9)` wird zu `fast + 9 * (48000000 / 1000)`,
  also `1 + 432000`. Gemeint war `10 * 48000 = 480000`.
- Parität: `3` ist keiner der drei definierten Werte. Der Compiler kann
  das nicht merken, weil alles `int` ist.

**Lösung:** [`exercises/06-compile-time/solution/main.cpp`](../exercises/06-compile-time/solution/main.cpp).
Ausgabe:

```text
Konfiguration:
  CR-Wort:    0x10004403
  Teiler:     208
  Timeout:    480000 Takte
  Paritaet:   1
```

Was in der Nachbesprechung zu zeigen ist:

- Die Fehler sind alle Klammerfehler. Mit Klammern in den Makros wären die
  Werte richtig. Die Lösung ist trotzdem nicht „mehr Klammern“, weil die
  Klammerregel bei jedem neuen Makro wieder befolgt werden muss und bei
  doppelter Auswertung nicht hilft. Funktionen haben das Problem nicht.
- Typen: `std::uint32_t` für Adressen und Teiler. In der Makro-Fassung ist
  `0x40011000` ein `int` oder `unsigned`, je nach Wert und Plattform. Das ist
  eine weitere Quelle für stille Umwandlungen.
- **Zusatz 300 Baud:** `48000000 / 600 = 80000`, passt nicht in 16 Bit.
  Der `static_assert` bricht die Übersetzung ab (geprüft). In der
  Makro-Fassung hätte man es am Oszilloskop gemerkt.
- **Zusatz C++11:** Die Lösung baut mit `-std=c++11` (geprüft), weil beide
  `constexpr`-Funktionen nur ein `return` haben. Mit lokalen Variablen
  oder `if` darin bräuchte man C++14.
- **Zusatz Laufzeitargument:** `timeout_cycles` ist eine Funktion. Das
  Argument wird einmal ausgewertet, als Ganzes, und dann eingesetzt. Ob zur
  Compile- oder Laufzeit, ist dafür egal. `constexpr` heißt „darf zur
  Compilezeit laufen“, nicht „muss“.
- Hersteller-Header selbst ändert man nicht. Man kapselt sie: eine eigene
  Datei mit `constexpr`-Werten, die aus den Makros abgeleitet und mit
  `static_assert` geprüft werden. Dann steht der Makro-Text an genau einer
  Stelle.

## Nachtrag: std::forward (wenn gefragt)

Aus 03 offen geblieben. Gehört hierher, weil es nur in Templates vorkommt.
Nicht als eigener Block, nur wenn die Gruppe danach fragt oder Zeit bleibt.

**Das Problem.** Eine Funktion soll ihr Argument an eine andere Funktion
weiterreichen, und zwar so, wie es hereinkam: als lvalue, wenn der Aufrufer
ein benanntes Objekt übergeben hat, als rvalue, wenn er ein temporäres
Objekt oder `std::move(x)` übergeben hat. Typischer Fall: eine Fabrik oder
ein `emplace`, das einen Konstruktor aufruft.

**Forwarding reference.** In einem Template ist `T&&` mit abgeleitetem `T`
keine rvalue-Referenz, sondern bindet an alles. Bei einem lvalue wird `T`
als `X&` abgeleitet, und `X& &&` kollabiert zu `X&`. Bei einem rvalue wird
`T` als `X` abgeleitet, und der Parameter ist `X&&`.

**Das Problem im Problem.** Im Rumpf hat der Parameter einen Namen, und
alles mit Namen ist ein lvalue. Wer ihn einfach weitergibt, gibt immer
einen lvalue weiter, und es wird kopiert. Wer `std::move` schreibt,
verschiebt immer, auch das benannte Objekt des Aufrufers.

**Die Lösung.** `std::forward<T>(arg)` (C++11) ist ein bedingter Cast: Ist
`T` eine lvalue-Referenz, bleibt es ein lvalue, sonst wird es ein rvalue.
`std::move` castet immer, `std::forward` nur, wenn das Argument ein rvalue
war.

```cpp
template <typename... Args>
auto emplace_back(Args&&... args) -> void {
    new (slot()) T(std::forward<Args>(args)...);
}
```

**Was die Teilnehmer davon brauchen:** lesen können, dass `T&&` in einem
Template etwas anderes ist als `Device&&` in einer normalen Funktion, und
dass `std::forward` dort richtig ist und `std::move` nicht. Selbst schreiben
müssen sie es selten.

## Nachtrag: `{}` statt `()` im Kurscode

Joachims Frage beim Durchgang (2026-12-12): Warum steht in
`fd_(hw::dev_open(addr))` eine runde Klammer? Antwort: aus Gewohnheit,
nicht mit Absicht. Seitdem ist der `after`- und `solution`-Code
vereinheitlicht, die Regel steht unter Stolpersteine in der
Teilnehmerfassung. Für die Durchführung:

- Der Anlass im Seminar ist b-silent-conversions. Wer dort `{}` gegen
  Verengung gesehen hat, fragt bei den Konstruktoren in 03 und 05 danach,
  wenn dort `()` stünde. Deshalb steht dort jetzt `{}`.
- Das stärkste Argument für `{}` ist nicht die Verengung bei `int`, sondern
  dass die Initialisierung überall gleich aussieht: Variable,
  Member-Initialisierung, Temporärobjekt, Rückgabe.
- Das stärkste Gegenargument ist `std::vector<int> v{3}`. Nicht wegreden,
  sondern als Regel mitgeben: Container mit `()`, alles andere mit `{}`.
  Die Core Guidelines (ES.23) empfehlen `{}` mit genau dieser Ausnahme.
- `auto x{1}` und Core Issue 1288 nur ansprechen, wenn jemand alte
  Compiler hat. Beides ist mit GCC 13 kein Thema, geprüft für `auto` mit
  `-std=c++11`, 1288 nicht geprüft, weil kein älterer Compiler da ist.
- Der `before`-Code bleibt bei `()`, das ist C++98, und `{}` für
  Nicht-Aggregate gab es dort nicht.

Geändert wurden alle Konstruktor-Initialisierungslisten, lokale Objekte
und Temporärobjekte in `after`, `solution`, `demo`, im Anhang und in
`trainer/03-deleter-code`. Ausnahmen mit `()`: die `std::vector`- und
`std::array`-Member und -Variablen (`ResultSetMetaData::names`,
`Probe::payload`, `block` in A3). Alle Programme bauen danach
warnungsfrei mit `-Wall -Wextra -Wpedantic` und geben dasselbe aus wie
vorher.

## Diskussionspunkte (Trainer)

**„Makros kann ich lesen, Templates nicht.“** Gegenfrage: „Kannst du
`2 * FRAME_SIZE` lesen?“ Makros sind leicht zu lesen und schwer zu
verstehen, weil man die Ersetzung im Kopf machen muss. Dann `RingBuffer`
zeigen und fragen, welche Zeile unklar ist. Erfahrungsgemäß nur die
erste, und die ist in einer Minute erklärt. (Meine Erwartung, mit dieser
Gruppe nicht erprobt.)

**„`auto` versteckt den Typ.“** Zustimmen, wo es stimmt. Eine brauchbare
Faustregel für die Gruppe: `auto`, wenn der Typ im selben Ausdruck steht
(`auto p = std::make_unique<Device>(...)`) oder wenn der exakte Typ der
Punkt ist (Summe, Iterator). Den Typ hinschreiben, wenn der Leser ihn zum
Verstehen braucht.

**„Unsere Toolchain kann kein `constexpr`.“** `constexpr` ist C++11. Wer nur
C++03 hat, hat `static const` im Namensraum für Konstanten und für
Compilezeitprüfungen den Trick mit einem Array negativer Größe. Das ist
kein Kursthema, aber gut zu wissen, falls ein Teilnehmer so eine Toolchain
hat.

**Ältere Toolchains:** `constexpr`, `static_assert`, `auto`, `{}`, `enum
class`, `std::lround` sind C++11. Erweiterte `constexpr`-Funktionen C++14,
`std::optional` und `inline`-Variablen C++17, `std::cmp_less` C++20.
