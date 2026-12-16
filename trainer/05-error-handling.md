# 05-error-handling — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/05-error-handling/README.md`](../examples/05-error-handling/README.md)
und [`exercises/05-error-handling/task.md`](../exercises/05-error-handling/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, warnungsfrei und mit der
angegebenen Ausgabe. `a-cleanup-cascade/after`, `d-fallible-construction`
und `solution/` zusätzlich mit `-fno-exceptions`; `solution/` und
`solution-zusatz/` zusätzlich mit `-std=c++14`. Über CMake mit dem Preset
`mingw-release` (unter Linux mit dem System-GCC) gebaut. Nicht geprüft:
MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 05 ist der erste Block an Tag 3. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| a-cleanup-cascade | 20 |
| b-exceptions | 20 |
| c-commit-rollback | 25 |
| d-fallible-construction | 15 |
| Übung 05 mit Nachbesprechung (ohne Zusatz) | 45 |
| Diskussion Exceptions ja/nein | 15 |

Gut zwei Stunden. d schließt die Frage aus 04 („und wenn der Konstruktor
scheitern kann?“), deshalb am Anfang des Tages kurz daran erinnern.

Die Haltung des Bausteins steht im Kundenvorschlag: Exceptions und
Fehlercodes sind gleichrangig. Nicht für Exceptions werben. Der Satz, der
tragen muss: „Der Gewinn liegt bei RAII, und den habt ihr auf beiden
Wegen.“ Wer das gegen Exceptions eingestellte Publikum mit Exceptions
überzeugen will, verliert die Gruppe für den Rest des Tages.

Reihenfolge: a zeigt den Gewinn ohne Exceptions, b denselben Code mit
Exceptions. Dann sieht jeder, dass der Unterschied klein ist. Erst danach c
und d.

## Beispiel a-cleanup-cascade

**Frage: Was hätte der Autor der Prüfsummen-Kontrolle in `before` wissen
müssen? Und in `after`?**

Antwort: In `before` hätte er wissen müssen, dass an dieser Stelle Sperre,
Deskriptor und Puffer belegt sind, und dass deshalb `rc = -4; goto give;`
richtig ist. Das steht nirgends, man muss die Funktion von oben lesen. In
`after` muss er nichts wissen. `return` ist an jeder Stelle richtig.

Was zu besprechen ist:

- `before` war vor der Änderung korrekt. `goto cleanup` ist kein schlechtes
  Muster, es ist ein zerbrechliches. Den Kollegen, die es seit Jahren
  benutzen, nicht unterstellen, sie hätten es falsch gemacht.
- Die Reihenfolge in `after`: `BusLock` wird zuerst angelegt und zuletzt
  zerstört. Das Gerät wird also geschlossen, solange der Bus noch gesperrt
  ist. Genau so, wie es das `goto`-Muster auch tut, nur ohne dass es
  jemand hinschreiben muss.
- `ReadResult` ist ein `struct` aus Fehler und Wert. Das ist die einfachste
  Form, die mit C++11 geht. `std::expected<int, ReadError>` (C++23) macht
  dasselbe mit besserer Schnittstelle. Wer C++17 hat, kann
  `std::variant<int, ReadError>` nehmen, das ist aber umständlicher zu
  lesen. Ich würde beim `struct` bleiben.
- `goto` über eine Initialisierung hinweg ist in C++ verboten. Deshalb
  steht in `before` der innere Block. In C geht das, und dort sieht man
  diesen Code oft ohne Block.

## Beispiel b-exceptions

Ein Einwand, der im Seminar sicher kommt: „Exceptions sollen Ablauf und
Fehlerbehandlung trennen. Wenn in der Funktion `if (...) throw` steht, ist
das wieder gemischt.“ Das stimmt, und
deshalb ist das Beispiel so gebaut, dass die Trennung sichtbar wird.

**Frage: Wo steht noch ein `if`, das einen Fehler erkennt, und warum dort?**

Antwort: In den RAII-Hüllen (`Device`-Konstruktor, `Device::read`,
`take_buffer`) und in `checksum`. Die C-Schicht meldet Fehler über
Rückgabewerte, also muss sie irgendwo jemand prüfen. Der richtige Ort ist
die unterste Schicht, die die C-Funktion aufruft, und zwar genau einmal.
Darüber (`read_block`, `read_all`) gibt es nur noch Ablauf. Die Trennung
ist also keine Eigenschaft von `throw`, sondern davon, wo geprüft wird.
Wer `if (fd < 0) throw` in jede Anwendungsfunktion schreibt, hat die
Fehlercodes nur umbenannt.

**Frage: Was müsste sich ändern, wenn ein fehlerhafter Sensor übersprungen
werden soll?**

Antwort: Nur die Stelle, die entscheidet. `read_all` bekommt einen
`try/catch` um `read_block` und zählt den Sensor nicht mit. Gefangen wird
dort nur `SensorError`: Ein einzelner Sensor ist verzichtbar, ein leerer
Pufferpool nicht. `BufferExhausted` muss weiter nach oben, sonst
überspringt `read_all` stillschweigend jeden Sensor und meldet Summe 0.
Ohne die fachlichen Typen ginge diese Unterscheidung nur über den Text von
`what()`. `read_block`
und die Hüllen bleiben unverändert. Das ist der eigentliche Vorteil: Wo
behandelt wird, ist eine Entscheidung des Aufrufers, nicht des Aufgerufenen.
Ein `catch` gehört dorthin, wo jemand weiß, was zu tun ist, nicht an jeden
Aufruf. Ein `try/catch` um jeden einzelnen Aufruf ist nur ein `if` mit
mehr Schreibarbeit.

Was zu besprechen ist:

- Der Vergleich mit `a-cleanup-cascade/after`: Dort muss jede Ebene den
  Fehler prüfen und weiterreichen (`if (!dev.valid()) return ...`). Mit
  Exceptions entfällt das Durchreichen. Bei einer Ebene ist der
  Unterschied klein, bei fünf Ebenen groß. Das ist das ehrliche Argument
  für Exceptions, und zugleich die Antwort auf die Frage, wann sie sich
  lohnen.
- Die Hüllen sind hier stärker als in a: `Device` hat keinen leeren Zustand
  mehr, weil der Konstruktor wirft, statt ein ungültiges Objekt
  anzulegen. Die Invariante „ein `Device` ist offen“ gilt ohne Ausnahme.
  Ohne Exceptions geht das nur über die Fabrikfunktion aus d.
- Codegröße, gemessen mit GCC 13.3 unter Linux, `-O2`, `size`, Abschnitt
  `text`, an der ersten Fassung dieses Beispiels: `a-cleanup-cascade/after`
  2461 Bytes, mit `-fno-exceptions -fno-asynchronous-unwind-tables` 2361
  Bytes, die Exception-Fassung 4413 Bytes. Die Zahlen gelten für ein
  dynamisch gegen libstdc++ gelinktes Programm. Auf einem Controller mit
  statisch gelinkter Laufzeit kommt die Exception-Laufzeit dazu, das sind
  typischerweise einige zehn KB (nicht gemessen, hängt stark von der
  Toolchain ab). Das ist der ehrliche Kern von „Exceptions gehen bei uns
  nicht“.
- Was im Gutfall passiert: bei den tabellenbasierten Implementierungen
  (GCC, MSVC auf x64) fast nichts. Der Preis ist die Größe und die Zeit
  beim Werfen. Nicht nachgemessen.
- Die fachlichen Exceptions in `errors.hpp` sind die einzige Vererbung in
  Baustein 05, und zwar bewusst: Eine Hierarchie von Ausnahmeklassen ist
  der Mechanismus, mit dem `catch` grob oder fein fangen kann. Sie dient
  nicht der Wiederverwendung von Code. Wer fragt, warum das Seminar sonst
  Vererbung meidet und hier nicht: Hier wird nie über einen Basiszeiger
  ein virtuelles Verhalten aufgerufen (außer `what()`), die Typen sind
  reine Etiketten mit Nutzdaten (`address()`).
- Ableiten von `std::runtime_error` statt direkt von `std::exception`:
  Damit fängt ein vorhandenes `catch (const std::exception&)` die neuen
  Typen weiterhin, und `what()` ist schon implementiert. `using
  Basis::Basis;` erbt die Konstruktoren (C++11).
- Gefangen wird per `const&`. Per Wert würde ein `ChecksumError`, der als
  `SensorError` gefangen wird, abgeschnitten (slicing).
- Alternative ohne eigene Klassen, wenn gefragt: `std::system_error` mit
  `std::error_code` (beide C++11) trägt einen Fehlercode, unterschieden
  wird dann im `catch` über `e.code()`. Die Adresse des Sensors hätte darin
  keinen Platz.

## Beispiel c-commit-rollback

**Frage: Welcher Schritt darf in beiden Fassungen auf keinen Fall
scheitern, und warum kann er es nicht? Woran entscheidest du, welche
Fassung passt?**

Antwort: In `after` ist es `t = next;`, die Zuweisung eines
`std::array<int, 4>`. In `after-two-phase` ist es Phase 2, das Schreiben von
`int`-Werten an Indizes, die Phase 1 geprüft hat. In `after-swap` ist es
`std::swap(t, next)`. Für ein `std::array<int, 4>` ist das `noexcept` und vertauscht 16
Bytes. Beides kann weder einen Fehlercode liefern noch werfen.

Die Entscheidung: Ist jeder Eintrag für sich prüfbar, und kann das
Anwenden nicht scheitern, reichen zwei Phasen ohne Kopie (`after-two-phase`). Hängt
die Regel vom Ergebnis ab (Summe, Reihenfolge, gegenseitige
Überschreibung) oder kann das Anwenden selbst scheitern (Allokation,
Schreiben in Hardware), braucht man einen zweiten Zustand, an dem man
arbeitet (`after-swap`).

Reihenfolge im Seminar: `after` zuerst, weil man an der Kopie das Prinzip
am leichtesten sieht. Dann die Frage in die Runde, ob die Kopie hier nötig
ist. Joachims Einwand beim Durchgang („erzeugt doch Ballast beim
Kopieren“) ist genau der, den man hören will. Die Antwort ist
`after-two-phase`, und `after-swap` zeigt, wann die Kopie sich lohnt.

Was zu besprechen ist:

- Das ist dieselbe Idee wie copy-and-swap aus 03, nur ohne Klasse. Der
  Fachbegriff ist „starke Garantie“: Entweder klappt die Operation ganz,
  oder es hat sich nichts geändert.
- Die drei Stufen der Exception-Sicherheit kurz nennen, weil sie auch für
  Fehlercodes gelten: keine Garantie (`before`), Grundgarantie (nichts
  geht verloren, aber der Zustand kann sich geändert haben), starke
  Garantie (`after`), dazu „wirft nie“ (`noexcept`).
- Kosten in `after-swap`: eine Kopie der Tabelle, hier 16 Bytes. Bei
  großen Strukturen ist das echter Ballast. Dann arbeitet man an einem
  zweiten, vorab angelegten Puffer und tauscht am Ende Zeiger oder Index,
  beides `noexcept`, und Platz für zwei Zustände braucht man ohnehin.
- In `after` sind es sogar zwei Kopien: `GainTable next = t;` und beim
  Festschreiben `t = next;`. Kommt die Frage nach großen Tabellen, gibt
  es drei Antworten. Prüfen vor Schreiben (`after-two-phase`), wenn nur die
  Prüfung scheitern kann. `t = std::move(next);` oder `swap`, wenn die
  Daten auf dem Heap liegen; das macht das Festschreiben billig, die erste
  Kopie bleibt, und bei `std::array` oder C-Feldern bringt es nichts. Oder
  ein Änderungsprotokoll: direkt schreiben, alte Werte merken und im
  Fehlerfall zurückschreiben. Das ist billig bei wenigen Änderungen an
  großen Tabellen, aber selbst fehleranfällig, denn das Zurückschreiben
  darf nicht scheitern.
- Kernaussage: Die Kopie ist nicht die starke Garantie, sondern nur der
  einfachste Weg dorthin.
- Ehrlich bleiben: Die Summenregel in `after-swap` ließe sich auch ohne
  Kopie prüfen, indem man in Phase 1 die Endsumme ausrechnet. Bei einer
  Summe ist das leicht. Bei Regeln, die die fertige Tabelle als Ganzes
  brauchen, schreibt man damit die Anwendungslogik ein zweites Mal, und
  die Kopie ist die einfachere und sicherere Lösung.
- `t = next;` statt `std::swap` wäre hier genauso sicher, weil die
  Zuweisung eines `std::array<int, 4>` nicht scheitern kann. Bei einem
  Member, der allokiert (etwa `std::vector`), kann die Zuweisung werfen,
  `swap` nicht. Deshalb steht `swap` im Code: Das Muster hält auch dann.
- `static_cast<std::size_t>` beim Index: `-Wsign-conversion` ist nicht in
  `-Wall -Wextra`, aber manche Teilnehmer haben es an. Nicht vertiefen.

## Beispiel d-fallible-construction

**Frage: Was sagt `std::optional` dem Aufrufer nicht, und wie bekäme er es
heraus?**

Antwort: den Grund. Adresse 3 (kein Gerät) und Adresse 5 (Selbsttest
gescheitert) sehen gleich aus. Wege, den Grund mitzugeben: ein `struct`
mit Fehler und `optional`, `std::variant<SensorLink, OpenError>` (C++17),
`std::expected<SensorLink, OpenError>` (C++23), oder eine Exception aus dem
Konstruktor, wenn Exceptions erlaubt sind.

Was zu besprechen ist:

- Der Konstruktor ist privat. Damit ist `open` der einzige Weg zu einem
  `SensorLink`, und jeder `SensorLink`, den es gibt, ist gültig. Das ist die
  Invariante aus 04, jetzt mit einer Bedingung, die sich erst zur Laufzeit
  zeigt.
- `std::optional<SensorLink>` geht, obwohl `SensorLink` nur verschoben werden
  kann (`Device` hat keinen Kopierkonstruktor). Das ist 03 in Anwendung.
- `[[nodiscard]]` auf `open`: GCC warnt mit `-Wunused-result`, das ist
  standardmäßig an. Geprüft.
- Für C++14-Toolchains ohne `std::optional`: das Muster aus Übung 03, ein
  Handle mit leerem Zustand und `valid()`. Das schwächt die Invariante
  („gültig oder leer“), ist aber ehrlich, solange jeder Benutzer `valid()`
  prüft. Eine eigene kleine `Optional`-Klasse ist möglich, aber nicht
  trivial richtig zu schreiben (Ausrichtung, Destruktor, Move). Nicht im
  Kurs schreiben lassen.

## Übung 05

**Schritt 1, durch Lesen:**

- Slot 2: `flash::begin` scheitert, `return -1` ohne `bus_unlock`. Die
  Sperre bleibt gehalten.
- Slot 3: `write` scheitert, `bus_unlock` wird aufgerufen, aber der
  Schreibvorgang wird nicht mit `abort` beendet. Er bleibt offen.

Ausgabe `start`:

```text
  begin(slot 1)
  commit(101)
Slot 1: rc=0
Slot 2: rc=-1
  begin(slot 3)
Slot 3: rc=-2
Sperren gehalten: 1, offene Schreibvorgaenge: 1, festgeschrieben: 1
```

**Lösung:** [`exercises/05-error-handling/solution/main.cpp`](../exercises/05-error-handling/solution/main.cpp).
Ausgabe:

```text
  begin(slot 1)
  commit(101)
Slot 1: fehler=0
Slot 2: fehler=1
  begin(slot 3)
  abort(103)
Slot 3: fehler=2
Sperren gehalten: 0, offene Schreibvorgaenge: 0, festgeschrieben: 1
```

**Zusatz:** [`solution-zusatz/main.cpp`](../exercises/05-error-handling/solution-zusatz/main.cpp),
gleiche Abfolge mit „Slot belegt“ und „Datensatz ungueltig“ als Meldung.

Was in der Nachbesprechung zu zeigen ist:

- **`commit()` setzt den Handle auf -1.** Danach weiß der Destruktor, dass
  nichts mehr abzubrechen ist. Das ist dasselbe Muster wie der leere Zustand
  nach einem Move in 03. Der häufigste Fehler (erwartet, nicht erprobt):
  ein `bool committed_`, das in `commit()` vergessen wird, oder `commit()`
  ruft `flash::commit` auf und der Destruktor danach noch `abort`.
- **Warum `abort` im Destruktor und nicht `commit`:** Ein Destruktor läuft
  auch auf Fehlerpfaden. Wer dort festschreibt, schreibt halbe Daten fest.
  Festschreiben ist eine bewusste Handlung und gehört in eine eigene
  Funktion, die einen Fehler melden kann. Das beantwortet auch die zweite
  Zusatzfrage: Könnte `flash::commit` scheitern, gibt `commit()` einen
  Fehler zurück (oder wirft), und der Aufrufer entscheidet. Ein Destruktor
  könnte das nicht.
- **Reihenfolge:** `lock` wird vor `tx` angelegt und nach `tx` zerstört.
  Der Abbruch passiert also, während die Sperre noch gehalten wird. Das
  verlangt die Schicht.
- **Zusatz, Konstruktor wirft:** Der Destruktor von `FlashTransaction` wird
  nicht aufgerufen, weil das Objekt nie fertig war. Er muss auch nicht, weil
  `begin` gescheitert ist und nichts abzubrechen ist. `lock` war schon
  fertig und wird beim Unwinding freigegeben. Genau deshalb gehören Sperre
  und Transaktion in zwei Objekte und nicht in eines.
- **Diese Klasse ist ein allgemeines Muster.** Datenbank-Transaktion,
  Firmware-Update mit Bestätigung, Konfiguration mit „Übernehmen“: überall
  „abbrechen, wenn niemand bestätigt hat“.

## Diskussionspunkte (Trainer)

**„Bei uns sind Exceptions verboten.“** Nicht dagegen argumentieren. Die
Vorgabe hat Gründe (Codegröße, Determinismus, Zertifizierung, alte
Toolchains). Zeigen, dass a-after alles Wesentliche ohne Exceptions
leistet. Wer nachfragt, wann Exceptions sinnvoll wären: wenn ein Fehler
viele Ebenen weit nach oben muss und jede Ebene nur durchreichen würde.

**„Dann sind ja alle Konstruktoren nutzlos, die scheitern können.“** Nein:
Erst versuchen, das Scheitern mit Typen zu verhindern (04). Was übrig
bleibt, geht über eine Fabrikfunktion (d). Das sind weniger Fälle, als man
denkt.

**„`std::optional` gibt es bei uns nicht.“** Dann das leere Handle aus 03.
Die Invariante ist schwächer, aber der Aufräumcode verschwindet trotzdem.

**`-fno-exceptions` und die Standardbibliothek:** Teilnehmer, die ohne
Exceptions bauen und `std::vector` benutzen dürfen, wissen oft nicht, dass
`at()`, `push_back` bei vollem Speicher und `optional::value()` dann das
Programm beenden. Das ist kein Grund gegen die Bibliothek, aber ein Grund,
vorher zu prüfen.

**Ältere Toolchains:** `enum class`, `= delete`, `std::exchange` (C++14),
`std::array` sind ab C++11/14 da. `std::optional` und `[[nodiscard]]` sind
C++17, `std::expected` C++23. Unter C++14 gibt es für `[[nodiscard]]`
`__attribute__((warn_unused_result))` bei GCC und `_Check_return_` (SAL)
bei MSVC (letzteres wirkt nur mit `/analyze`, nicht geprüft).
