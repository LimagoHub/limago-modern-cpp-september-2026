# 07-expressing-intent — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/07-expressing-intent/README.md`](../examples/07-expressing-intent/README.md)
und [`exercises/07-expressing-intent/task.md`](../exercises/07-expressing-intent/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, `after` und `solution`
warnungsfrei und mit der angegebenen Ausgabe. `b-array-span/after` und die
Lösung der Übung zusätzlich mit `-std=c++11` und mit
`-fsanitize=address,undefined` ohne Befund. Über CMake mit dem Preset
`mingw-release` (unter Linux mit dem System-GCC) gebaut. Nicht geprüft:
MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 07 ist der erste Block an Tag 4, vor 08. Geschätzt, nicht
gemessen:

| Teil | Minuten |
|---|---|
| a-loops-algorithms | 25 |
| b-array-span | 25 |
| c-string-view | 20 |
| Übung 07 mit Nachbesprechung | 40 |
| Diskussion | 15 |

Gut zwei Stunden. Der Block ist der unaufgeregteste des Kurses: kein neues
Modell im Kopf, sondern Namen für Dinge, die alle täglich tun. Das ist
seine Stärke bei Skeptikern. Die Gefahr ist, dass er als Stilfrage
abgetan wird. Dagegen helfen die Fehler in den `before`-Fassungen, die
alle echt sind und keiner abstürzt.

Abgrenzung: Lambdas als Sprachmittel waren im Konzeptheft schon da und
kamen in 03 und 06 vor. Hier sind sie Werkzeug, keine Neuigkeit.
`std::optional` (C++17) war 05 und 06. Anhang A6 zeigt `remove_if` ohne
`erase` auf einem `vector`, darauf kann man verweisen.

**Eine Entscheidung, die du kennen solltest:** Der Kundenvorschlag nennt
`span`. `std::span` ist C++20 und gehört nicht zum Kursumfang C++11/14/17.
Ich habe deshalb eine eigene `Span<T>` in `span.hpp` beigelegt, eine
Teilmenge von `std::span` (Konstruktoren aus Zeiger plus Länge und aus
`std::array`, `first`, `last`, `subspan`, `begin`/`end`, `operator[]` mit
`assert`), in C++11 geschrieben. Die Namen sind dieselben, damit der
spätere Umstieg auf `std::span` ein Suchen-und-Ersetzen ist. Alternative
wäre `gsl::span` aus der Guidelines Support Library, das ist aber eine
externe Abhängigkeit, und CLAUDE.md schließt die aus.

## Beispiel a-loops-algorithms

**Frage: In welcher der vier Methoden steckt der Fehler, und wie lange
braucht ihr, um das zu sehen?**

Antwort: in `remove_dropouts`. Nach dem Verschieben steht an Stelle `i` ein
neues Element, aber die Schleife zählt `i` trotzdem hoch. Zwei Aussetzer
direkt hintereinander, und der zweite wird übersprungen. Alle anderen
Methoden sind richtig und liefern aus falschen Daten falsche Ergebnisse:
Das Minimum ist der stehengebliebene Aussetzer, und der Index der ersten
Sättigung ist um eins verschoben. `count_above` liefert zufällig das
richtige Ergebnis, weil -32768 unter jeder Grenze liegt.

**Der Einwand „das gab es doch schon in C++98“** kommt, und er stimmt:
`remove_if`, `count_if`, `find_if` und `min_element` sind C++98. Ohne
Lambdas brauchte aber jede Bedingung einen eigenen Funktor, eine Klasse
irgendwo außerhalb der Funktion, und die Grenze `3000` musste über einen
Konstruktor hinein. Das war mehr Code als die Schleife, deshalb hat
kaum jemand es getan. Was C++11 geändert hat, ist nicht der Algorithmus,
sondern dass die Bedingung an der Aufrufstelle stehen kann.

Erwartbar ist, dass einige zuerst `minimum` verdächtigen, weil dort die
falsche Zahl erscheint. Das ist der Punkt: Der Fehler zeigt sich an einer
anderen Stelle, als er entsteht.

Was zu besprechen ist:

- `remove_if` (C++98) verschiebt in einem Durchlauf, statt bei jedem Treffer
  den Rest umzukopieren. Die `before`-Fassung ist quadratisch, `remove_if` linear.
  Bei 10 Werten egal, bei einem Puffer von 4096 nicht.
- Die behaltenen Elemente bleiben in ihrer Reihenfolge (das garantiert
  der Standard für `remove_if`). Hinter dem neuen Ende steht Unbestimmtes.
- Der Bereich `first`, `last` ersetzt die Variable `n`. Danach kann keine
  Auswertung mehr über das falsche Ende laufen.
- `minimum` in `before` liest bei `n_ == 0` `s_[0]`. Das Array hat zwar 16
  Plätze, aber mit einem leeren Bereich ist das Ergebnis Unsinn, und bei
  einem Zeiger auf einen leeren Puffer undefined behavior. `min_element`
  gibt `last` zurück, und `after` prüft das.
- Codegen, gemessen mit GCC 13.3 `-O2` auf x86-64: eine Zählschleife über
  `int16_t` als Indexschleife und als `count_if` mit Lambda ergeben dieselbe
  innere Schleife (sieben Befehle), der einzige Unterschied ist `addl`
  gegen `addq`, weil `count_if` einen `ptrdiff_t` zurückgibt. Das gehört
  eigentlich nach 08, ist aber die Antwort auf „was kostet das“.

## Beispiel b-array-span

**Frage: Welche Funktionen in eurem Code nehmen Zeiger und Länge? Woher
weiß der Aufrufer, ob die Länge Bytes oder Elemente meint?**

Erwartbare Antwort: viele, und aus der Doku oder dem Namen, wenn es gut
läuft. `memcpy` meint Bytes, eine eigene `sum16(const uint16_t*, size_t)`
meint wahrscheinlich Elemente, sicher weiß man es nicht. Eine `Span<T>`
zählt Elemente vom Typ `T`, und die Länge wird beim Erzeugen aus dem Array
genommen, nicht hingeschrieben.

Was zu besprechen ist:

- `sizeof` auf einem Array-Parameter: GCC warnt hier sogar ohne `-Wall`
  (`-Wsizeof-array-argument` ist standardmäßig an), geprüft mit GCC 13.3.
  Die Warnung erscheint also auch in `before`. Ob MSVC warnt, habe ich
  nicht geprüft. Der Punkt bleibt: Die Größe in der Klammer eines
  Parameters ist für den Compiler bedeutungslos.
- Ehrlich bleiben: Schon C++98 konnte die Größe retten, mit
  `template <std::size_t N> void clear_buffer(uint8_t (&buf)[N])`. Das
  steht in kaum einem Projekt, weil die Syntax abschreckt und eine
  Hilfsbibliothek mit Zeiger plus Länge für alle Puffergrößen passt.
  `std::array` und `Span` machen dasselbe lesbar. Wer das einwendet, hat
  recht, und der zweite Fehler (Teilbereich) bleibt auch mit
  Array-Referenz bestehen.
- `std::array<T, N>` per Referenz übergeben behält `N`. Kostet nichts, das
  ist ein Zeiger. `fill` statt `memset`.
- Der zweite Fehler (Kopf nicht von der Länge abgezogen) ist die häufigste
  Form von Zeiger-plus-Länge-Fehlern: Zeiger und Länge werden getrennt
  angepasst, und eine der beiden Anpassungen fehlt. `subspan(header)` passt
  beides in einem Schritt an.
- Die `assert`s in `Span` prüfen nur im Debug-Build. Im Release ist
  `Span` so billig wie Zeiger plus Länge, weil es genau das ist (16 Bytes
  auf 64 Bit). `std::span` (C++20) prüft in `operator[]` gar nicht, erst
  C++26 bringt eine geprüfte Variante, das nur erwähnen, wenn gefragt. Ich
  bin mir bei C++26 nicht sicher, ob es so beschlossen ist; im Zweifel
  weglassen.
- Wer die Teilnehmer `span.hpp` lesen lässt: Die drei Konstruktor-Templates
  sind das einzige, was nach Template aussieht. Lesen reicht, wie in 06.

## Beispiel c-string-view

**Frage: Wie viele Festpuffer mit „das reicht schon“-Größe gibt es in eurem
Protokollcode?**

Keine Antwort erwartet, die Frage ist zum Mitnehmen. Wer antwortet, nennt
meist eine Zahl mit „einige“.

Was zu besprechen ist:

- Mit `std::string` hätte C++98 weder abgeschnitten noch die Zeile
  zerstört, aber jedes `substr` kopiert und allokiert. Für die Teilnehmer
  ohne Heap ist das keine Option, deshalb ist `before` mit Festpuffern
  geschrieben. `string_view` ist das, was diese Gruppe immer wollte: Teile
  eines Puffers, ohne Kopie und ohne Heap.
- `strtok` schreibt Nullen in den Puffer und hält einen versteckten Zustand
  zwischen Aufrufen. Nicht reentrant, nicht threadsicher. Das ist der
  Grund, warum `before` überhaupt kopieren muss.
- `strncpy` mit Abschneiden ist kein Fehler im Sinne von undefined
  behavior, sondern ein stiller Datenverlust. Die Ausgabe zeigt ihn.
- `atoi` meldet keine Fehler: `atoi("12x")` ist 12, `atoi("x")` ist 0, und
  `atoi(NULL)` stürzt ab, was bei einem Kommando mit nur zwei Wörtern in
  `before` passieren würde. `std::from_chars` (C++17) meldet über `ec` und
  `ptr`, ob und wie weit gelesen wurde, wirft nicht und allokiert nicht.
- `string_view` kann nicht verlängert werden und gehört niemandem. Das
  ist die Verbindung zu 01: `handle` benutzt den Puffer, besitzt ihn nicht.
- Was es in C++17 nicht gibt: `starts_with` und `ends_with` (C++20),
  `contains` (C++23). In C++17 schreibt man `sv.substr(0, 3) == "SET"`
  oder `sv.compare(0, 3, "SET") == 0`.

## Übung 07

Lösung: [`exercises/07-expressing-intent/solution/main.cpp`](../exercises/07-expressing-intent/solution/main.cpp).

Der Fehler: `last_error` beginnt bei `i = n` statt `n - 1` und hört vor `0`
auf. Gelesen wird `log[8]`, ein Rest aus einem älteren Durchlauf, der
zufällig ein Fehler ist. Kein Absturz, weil der Speicher 10 Plätze hat. Mit
einem Speicher von genau 8 Plätzen wäre es undefined behavior.

Schritt 1 ist der wichtigste. Gib dafür 5 Minuten, ohne Compiler. Die
meisten finden den Fehler über die Ausgabe „Index 8“ bei 8 gültigen
Einträgen. Wer ihn über den Code findet, hat ihn an der Schleifengrenze
gefunden, nicht am Inhalt, und das ist die Pointe: Die Grenze ist die
Stelle, an der man prüfen muss, und Algorithmen haben keine.

Zu den Zusatzfragen:

- Ohne `first(8)`: 3 Fehler, 154 ms, nicht sortiert, Index 8. Die Reste
  zählen mit. Die Sicht ist die einzige Stelle, an der „8 gültig“ steht,
  vorher stand die 8 in `main` und musste an jede Funktion mitgegeben
  werden.
- Die richtige Schleife: `for (int i = n - 1; i >= 0; --i)`. Mit `size_t`
  statt `int` wäre `i >= 0` immer wahr (Endlosschleife), die Brücke zu 06.
  Ob `reverse_iterator` besser lesbar ist, ist eine echte Diskussion. Meine
  Position: Für `last_error` ist eine richtige Schleife vertretbar, für
  die anderen drei nicht.
- `-std=c++11`: Die Lösung übersetzt, geprüft. `span.hpp` ist C++11, die
  Lambdas auch. Generische Lambdas mit `auto`-Parametern wären C++14.

Typische Fragen in der Nachbesprechung:

- *Warum ist `is_error` eine Funktion und kein Lambda?* Weil drei Stellen
  sie brauchen. Ein Lambda in einer Variablen (`const auto is_error =
  [](...){...};`) ginge auch. Eine freie Funktion ist dort lesbarer.
- *Warum `accumulate` mit Lambda statt `count_if` plus Schleife?* Weil die
  Summe nur über Fehler läuft. Alternative: erst die Fehler herausfiltern,
  aber dafür braucht es ohne Ranges (C++20) einen Zwischenspeicher.
- *`accumulate` und der Typ des Startwerts:* `0u` macht die Summe
  `unsigned`. Mit `0` wäre sie `int`, mit `std::uint16_t{0}` würde sie bei
  jedem Schritt auf 16 Bit abgeschnitten. Der Startwert bestimmt den Typ,
  nicht das Ergebnis des Lambdas.

## Diskussion

**„Eigene Schleifen sind klarer als Algorithmen.“** Nicht wegreden. Es gibt
Fälle, in denen das stimmt: Rückwärtssuche, Schleifen mit zwei Abbrüchen,
Schleifen über zwei Bereiche mit unterschiedlicher Schrittweite. Die
Gegenfrage ist, wie oft das in ihrem Code der Fall ist und wie oft die
Schleife ein `count_if` oder `find_if` ist. Beispiel a ist das Argument:
Drei der vier Schleifen dort sind Standardfälle, und die eine fehlerhafte
ist ein Standardfall.

**„Die Standardbibliothek allokiert, das geht bei uns nicht.“** Konkret
werden: Welcher Teil? `vector`, `string`, `function`, `shared_ptr`,
Streams. Nicht: `array`, `string_view`, `optional`, Algorithmen (außer
`stable_*` und `inplace_merge`), Lambdas, `unique_ptr` mit eigenem Deleter.
Wer mit `-fno-exceptions` baut: Die Algorithmen werfen nicht von sich aus,
nur wenn das Lambda oder der Elementtyp wirft.

Geprüft: Alle drei `after`-Fassungen und die Lösung laufen mit einem
ersetzten globalen `operator new`, der abbricht, durch, und `nm` findet in
den mit `-O2` gebauten Programmen weder `operator new` noch `malloc`. Das
ist auch der Weg, den die Teilnehmer selbst gehen können.

**Ranges (C++20).** Wird gefragt werden, weil `std::ranges::count_if(log,
is_error)` ohne `begin`/`end` auskommt. Antwort: ja, C++20, nicht im
Kursumfang. Die Algorithmen hier sind die Grundlage dafür.

## Für die Nachbereitung

- Konzeptheft: Kapitel „Absicht ausdrücken: Algorithmen, Sichten,
  `std::array`“, dazu die Einwände „Eigene Schleifen sind klarer“ und „Die
  Standardbibliothek allokiert“.
