# 03-move — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/03-move/README.md`](../examples/03-move/README.md)
und [`exercises/03-move/task.md`](../exercises/03-move/task.md). Das
Deleter-Material hat eine eigene Trainerfassung:
[`03-deleter.md`](03-deleter.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, warnungsfrei und mit der
angegebenen Ausgabe; die Lösung der Übung zusätzlich mit `-std=c++14`
(gleiche Ausgabe) und mit AddressSanitizer/UBSan ohne Befund; der Start
der Übung zusätzlich mit `-std=c++98`. Über CMake mit dem Preset
`mingw-release` (unter Linux mit dem System-GCC) gebaut. Nicht geprüft:
MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 03 ist der erste Block an Tag 2. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| a-move-is-cast | 15 |
| b-sample-buffer | 25 |
| Übung 03 mit Nachbesprechung | 45 |
| c-pool-deleter (Übung A der Deleter-Fassung) | 20 |
| Deleter-Übungen B bis D, wenn Zeit ist | 30 bis 40 |
| Diskussion | 10 |

Ohne B bis D sind das knapp zwei Stunden, mit ihnen eher zweieinhalb. Wenn
es eng wird, B bis D weglassen: Sie vertiefen, tragen aber den roten Faden
nicht.

Reihenfolge mit Absicht: erst `std::move` als Cast (a), dann die Rule of
Five an einem Datentyp (b), dann die Übung an einer Ressource, zuletzt der
Deleter (c), weil er voraussetzt, dass die Move-Zuweisung verstanden ist.

`std::forward` und forwarding references gehören nicht hierher, sondern zu
06 (Templates). Wenn die Frage kommt: „`std::move` castet immer,
`std::forward` nur, wenn das Argument ein rvalue war. Das braucht man erst
in Templates.“

## Beispiel a-move-is-cast

**Frage: Warum wird bei `std::move(c)` kopiert, und warum meldet der
Compiler nichts?**

Antwort: `std::move(c)` ist `static_cast<const Probe&&>(c)`. Der
Move-Konstruktor nimmt `Probe&&`, und ein `const`-rvalue bindet nicht an
eine nicht-`const` rvalue-Referenz. Der Kopierkonstruktor nimmt
`const Probe&`, und daran bindet jeder Ausdruck vom Typ `const Probe`. Die
Überladungsauflösung findet also eine gültige Funktion, es gibt nichts zu
melden. Aus Sicht des Compilers ist das korrektes Programm, nur nicht das,
was der Autor gemeint hat.

Was zu besprechen ist:

- Zeile 1 (`auto&& r = std::move(a);`) zählt nichts. Das ist der Beweis,
  dass `std::move` nichts bewegt. Bewegt wird erst, wenn ein Konstruktor
  oder eine Zuweisung den rvalue annimmt.
- `a.value` ist nach dem Move -1, weil `Probe` das so festlegt. Die Sprache
  schreibt dem verlassenen Objekt keinen Zustand vor.
- Bei `int` gibt es keinen Unterschied zwischen Move und Kopie. Für
  Ganzzahlen, Zeiger und Strukturen daraus ist Move eine Kopie. Das wird
  in b wichtig: Ein roher Zeiger wird beim Move kopiert, nicht genullt.

Wo `const` und `std::move` im echten Code zusammentreffen: Member einer
`const`-Methode, `const`-Parameter, die „aus Gewohnheit“ `const` sind und
dann in einen Member verschoben werden sollen.

## Beispiel b-sample-buffer

**Frage: Wo steckt der dritte Fehler?**

Antwort: In der Kopierzuweisung. Bei `a = a` gibt sie zuerst `data_` frei
und kopiert dann aus `o.data_`, das derselbe, jetzt freigegebene Speicher
ist. Das ist undefined behavior. Ein `if (this != &o)` repariert die
Selbstzuweisung, aber nicht den zweiten Mangel: Wirft `new` in `init_from`,
ist `data_` schon freigegeben und das Objekt hält einen hängenden Zeiger,
dessen Destruktor später noch einmal `delete[]` aufruft. Copy-and-swap löst
beides, weil erst kopiert und dann getauscht wird.

Bewusst nicht in `main` gezeigt, weil es undefined behavior wäre und die
Ausgabe nichts beweisen würde. Wer es sehen will: `a = a;` einfügen und mit
`-fsanitize=address` bauen (nur GCC unter Linux geprüft; MinGW bringt
keinen AddressSanitizer mit, MSVC hat `/fsanitize=address`, hier nicht
ausprobiert).

**Frage: Warum kopiert der `vector`, obwohl es einen Move-Konstruktor gibt?**

Antwort: Beim Wachsen muss `std::vector` die alten Elemente in den neuen
Speicher bringen. Wirft dabei ein Move, sind die bereits verschobenen
Elemente im alten Speicher verlassen und der `vector` kann seinen alten
Zustand nicht wiederherstellen. Der Standard verlangt für `push_back` und
`emplace_back` aber genau das (strong exception guarantee). Deshalb nimmt
die Bibliothek über `std::move_if_noexcept` den Move nur, wenn er `noexcept`
ist oder wenn es keinen Kopierkonstruktor gibt. In `before` gibt es eine
Kopie, und der Move ist nicht `noexcept`: kopiert.

Die 7 Kopien: Kapazität 1, 2, 4, 8 bei GCC, also beim 2., 3. und 5.
Element umziehen, 1 + 2 + 4 = 7. Bei MSVC wächst der `vector` um den Faktor
1,5, die Zahl ist dort eine andere (nicht nachgemessen).

Mit `-fno-exceptions` bleibt es bei 7 Kopien (geprüft, GCC 13.3). Das ist
der Punkt für die Skeptiker: `noexcept` ist eine Eigenschaft des Typs, die
die Bibliothek zur Compilezeit abfragt, kein Laufzeitmechanismus.

**Rückfrage aus der Vorbereitung: Reicht es, den Move-Konstruktor mit
`noexcept` zu deklarieren?**

Ja. In `before` genügt `SampleBuffer(SampleBuffer&& o) noexcept`, und aus 7
Kopien werden 7 Moves (geprüft mit einem Minimalbeispiel, GCC 13.3, C++11
und C++17). Die Move-Zuweisung bleibt dabei kaputt (Fehler 1), das ist ein
anderes Thema. Der Mechanismus in vier Schritten, so lässt er sich auch an
die Tafel bringen:

1. Was beim Wachsen passiert. `emplace_back` auf einen vollen `vector`
   (Kapazität 4, fünftes Element): neuen Puffer holen, Elemente 0..3 aus dem
   alten in den neuen Puffer bringen, das neue Element anlegen, die alten
   Elemente zerstören und den alten Puffer freigeben. Schiefgehen kann es
   beim Umziehen der Elemente.
2. Warum Kopieren sicher ist und Move nicht. Wirft die Kopie bei Element 2,
   sind die Elemente im alten Puffer unberührt. Der `vector` zerstört die
   fertigen Kopien 0 und 1, gibt den neuen Puffer frei und wirft weiter;
   alles ist wie vorher. Wirft dagegen der Move bei Element 2, sind die
   Elemente 0 und 1 im alten Puffer schon ausgeräumt (moved-from). Sie
   zurückzuschieben hieße wieder zu moven, und das könnte wieder werfen. Der
   alte Zustand ist nicht sicher herstellbar.
3. Was der Standard verlangt. Für das Einfügen eines einzelnen Elements am
   Ende (`push_back`, `emplace_back`) gilt: Wirft etwas, hat der Aufruf
   keine Wirkung, sofern `T` kopierbar ist oder der Move nicht wirft. Nur
   für einen nicht kopierbaren Typ mit werfendem Move ist der Zustand danach
   unspezifiziert. Dasselbe Muster gilt für `reserve` und das Umziehen bei
   `resize`.
4. Die Entscheidung fällt zur Compilezeit. `std::move_if_noexcept(x)`
   (C++11, `<utility>`) liefert `const T&`, also Kopie, wenn
   `!std::is_nothrow_move_constructible<T>::value &&
   std::is_copy_constructible<T>::value`; sonst `T&&`, also Move. libstdc++
   und die MSVC-STL machen intern dieselbe Abfrage. Der Compiler sieht nur
   die Deklaration, er prüft nicht, ob der Rumpf wirklich nicht wirft.
   `noexcept` ist ein Versprechen im Typ, und genau das passt zum roten
   Faden des Kurses.

Übersicht für die Tafel (gemessen mit 5 × `emplace_back`, GCC 13.3):

| Typ | kopierbar | Move `noexcept` | Ergebnis beim Wachsen | Garantie |
|---|---|---|---|---|
| `before` | ja | nein | 7 Kopien | strong |
| `before` + `noexcept` | ja | ja | 7 Moves | strong |
| nicht kopierbar, Move ohne `noexcept` | nein | nein | 7 Moves | keine strong |
| eigener Destruktor, sonst nichts | ja | (kein Move) | 7 Kopien | strong |
| Rule of Zero, Member mit `noexcept`-Move | ja | ja (implizit) | 7 Moves | strong |

Was man dazu wissen muss:

- Es zählt nur der Move-**Konstruktor**. Die Move-Zuweisung spielt beim
  Umziehen keine Rolle, wohl aber bei `insert` und `erase` in der Mitte,
  wo die Bibliothek ohnehin nur die basic guarantee gibt.
- Wirft eine `noexcept`-Funktion trotzdem, wird `std::terminate`
  aufgerufen. Das ist kein undefined behavior, aber auch kein Weiterwerfen
  (ob vorher der Stack abgebaut wird, ist implementation-defined). Also nur
  versprechen, was stimmt. Ein Move, der nur Zeiger, Handles und Größen
  umhängt, wirft praktisch nie.
- Der implizite oder mit `= default` erklärte Move-Konstruktor ist
  automatisch `noexcept`, wenn die Move-Konstruktoren aller Basen und
  Member es sind. Rule of Zero liefert das gratis; geprüft mit
  `static_assert(std::is_nothrow_move_constructible<T>::value, "")`
  (`_v`-Form ab C++17).
- In Templates, wo `T` unbekannt ist: bedingtes
  `noexcept(std::is_nothrow_move_constructible<T>::value)` (C++11).
- Bei `-fno-exceptions` ändert sich an den Type Traits nichts (siehe oben:
  weiter 7 Kopien). Auch in Projekten ohne Exceptions also `noexcept`
  schreiben, sonst bezahlt man die Kopien, ohne je davon zu profitieren.

Fallstricke:

- Ein selbst deklarierter Destruktor (oder Kopierkonstruktor bzw.
  Kopierzuweisung) unterdrückt den impliziten Move. Der `vector` kopiert
  dann immer, still und ohne Warnung. Das ist der häufigste Fall in alten
  Codebasen: ein leerer `~Device() {}` „zur Sicherheit“. Gemessen: 7 Kopien,
  `is_nothrow_move_constructible` ist `false`, obwohl der Member einen
  `noexcept`-Move hat.
- Ist der Typ nicht kopierbar (`unique_ptr`-Member, gelöschter
  Kopierkonstruktor) und der Move nicht `noexcept`, wird trotzdem gemovt.
  Man verliert die strong guarantee, ohne es zu merken. Das ist der Fall
  aus Übung 03 (Zusatz „`noexcept` weglassen“).
- Wird der Move-Konstruktor außerhalb der Klasse definiert, muss `noexcept`
  an Deklaration und Definition stehen; eine Abweichung ist ein
  Compilefehler.
- Ältere MSVC-Versionen vor VS 2015 kennen `noexcept` nicht (nur
  `throw()`). Aus dem Gedächtnis, nicht nachgeprüft; für den Compiler-Zoo
  der Teilnehmer klären.

Merksatz: *Der `vector` moved nur, wenn du ihm im Typ versprichst, dass der
Move nicht wirft.*

**Fehler 1, Move-Zuweisung:** übernimmt die Felder und vergisst den eigenen
Speicher. Ausgabe „1 Bloecke offen“.

Was in `after` zu zeigen ist:

- `std::exchange(o.data_, nullptr)` (C++14): liefert den alten Wert und
  setzt den neuen, in einem Ausdruck. Unter C++11 von Hand: erst kopieren,
  dann nullen.
- Die Zuweisung mit Parameter per Wert: Bei `b = a` wird der Parameter
  kopiert, bei `b = std::move(a)` verschoben. Der alte Inhalt von `b` landet
  im Parameter und stirbt mit ihm. Selbstzuweisung ist kein Sonderfall.
- Kosten: Copy-and-swap verschenkt die Möglichkeit, vorhandenen Speicher
  wiederzuverwenden, wenn die Kapazität reicht. Für einen Puffer, der oft
  gleich groß zugewiesen wird, kann eine eigene Kopierzuweisung schneller
  sein. Erst messen.
- Die `static_assert`-Zeile ist der eigentliche Gewinn: Wer später den
  Move-Konstruktor ändert und `noexcept` verliert, bekommt einen
  Compilefehler statt einer stillen Kopie.

Rule of Zero als Ausblick: Mit `std::vector<int>` statt `int*` schreibt
`SampleBuffer` keine einzige der fünf Funktionen, und alle sind richtig. In
Projekten ohne Heap: `std::array` plus Größe, ebenfalls Rule of Zero. Der
vollständige Vergleich (Stapel mit Rule of Five gegen Rule of Zero) liegt
in den Vorlagen als `a03-rule-of-five`, falls Bedarf besteht.

## Übung 03

**Schritt 1, durch Lesen:** `xdac0` antwortet nicht. `open_checked` hat das
Handle mit `new` angelegt, gibt `0` zurück und vergisst das Objekt. Der
Deskriptor 4 bleibt offen, und der Speicher für das Handle ist ebenfalls
verloren. Der Fehler ist eine Zeile, `delete h;` vor dem `return 0;`. Die
Lösung ist aber nicht diese Zeile, sondern dass niemand mehr `delete`
schreiben muss.

Ausgabe `start`:

```text
  open(adc0) -> fd 3
  open(xdac0) -> fd 4
  xdac0 antwortet nicht
  open(adc1) -> fd 5
am Bus: 2 Geraete
  open(adc2) -> fd 6
  close(fd 6)
  open(adc3) -> fd 6
  close(fd 6)
  close(fd 3)
  close(fd 5)
offene Deskriptoren: 1, Fehlbedienungen: 0
```

**Lösung:** [`exercises/03-move/solution/main.cpp`](../exercises/03-move/solution/main.cpp).
Ausgabe:

```text
  open(adc0) -> fd 3
  open(xdac0) -> fd 4
  xdac0 antwortet nicht
  close(fd 4)
  open(adc1) -> fd 4
am Bus: 2 Geraete
  open(adc2) -> fd 5
  open(adc3) -> fd 6
  close(fd 5)
  close(fd 6)
  close(fd 3)
  close(fd 4)
offene Deskriptoren: 0, Fehlbedienungen: 0
```

Die Reihenfolge am Ende: `spare` (fd 6) stirbt zuerst, weil es nach `bus`
angelegt wurde, dann der `vector` im `Bus` in Elementreihenfolge.

Was in der Nachbesprechung zu zeigen ist:

- `-1` ist der leere Zustand. Ein `int`-Deskriptor hat keinen
  eingebauten „leer“-Wert wie `nullptr`; man muss einen festlegen, und der
  Destruktor muss ihn respektieren. Bei POSIX ist `-1` naheliegend, bei
  Windows-`HANDLE` gibt es zwei (`NULL` und `INVALID_HANDLE_VALUE`), je
  nach API.
- `reset()` als einzige Stelle, die schließt. Destruktor und Move-Zuweisung
  rufen sie auf. Dann gibt es genau eine Stelle für `close`.
- `if (this != &other)` in der Move-Zuweisung: Ohne die Prüfung würde
  `h = std::move(h)` zuerst schließen und dann `-1` übernehmen. Ob man
  Selbst-Move schützen muss, ist umstritten. Die Standardbibliothek
  verlangt für ihre Typen nur, dass das Objekt danach gültig ist. Die
  Prüfung kostet einen Vergleich, ich würde sie für Ressourcen-Handles
  drin lassen.
- `open_checked` gibt ein benanntes Objekt zurück. Dafür braucht es seit
  jeher einen zugänglichen Kopier- oder Move-Konstruktor, auch in C++17;
  die garantierte Weglassung gilt nur für unbenannte Objekte. Mit dem
  C++98-Handle kompiliert das nicht.
- `attach(DeviceHandle h)`: Parameter per Wert für einen move-only Typ
  heißt „ich übernehme den Besitz“. Der Aufrufer muss `std::move`
  schreiben und sieht damit an der Aufrufstelle, dass sein Objekt danach
  leer ist.
- `Bus` hat keinen Destruktor, keinen Kopierschutz und keine
  Move-Operationen mehr. Er ist automatisch move-only, weil sein Member es
  ist. Das ist Rule of Zero.

**Typische Fehler in den Lösungen** (beide ausprobiert):

- Move-Konstruktor setzt die Quelle nicht auf `-1`: Beide Objekte
  schließen. In der Simulation fünf Fehlbedienungen. Im echten System ist
  es schlimmer als ein Fehlercode: Der zweite `close` trifft einen
  Deskriptor, den inzwischen ein anderer Teil des Programms geöffnet hat.
- Move-Zuweisung schließt das Ziel nicht vorher: `adc2` bleibt offen,
  „offene Deskriptoren: 1“.
- Häufig, aber harmlos: `return std::move(h);` in `open_checked`. GCC warnt
  mit `-Wpessimizing-move`. Anlass, den Stolperstein zu besprechen.

**Diskussionsfrage: Wie viele Moves bis zum `vector`?** Gemessen (GCC 13.3,
`-O2`): Beim ersten `attach` 2 (in den Parameter, dann `push_back`), beim
zweiten 3, weil der `vector` von Kapazität 1 auf 2 wächst und das erste
Element umzieht. Die Rückgabe aus `open_checked` kostete keinen Move (NRVO),
das ist aber nicht garantiert. Mit `bus.attach(open_checked(name))` und
einem `emplace_back` im Bus ginge es mit einem Move weniger, lohnt die
Diskussion aber nur, wenn die Gruppe danach fragt.

**Zusatz `noexcept` weglassen:** Der `vector` kopiert trotzdem nicht, weil
es keinen Kopierkonstruktor gibt. `move_if_noexcept` nimmt dann den Move,
auch wenn er werfen könnte, und die Bibliothek gibt für diesen Fall die
starke Garantie auf. Geprüft: gleiche Ausgabe ohne `noexcept`. Die
`static_assert`-Zeile schlägt natürlich an. Die Lehre: `noexcept` ist nicht
nur für den `vector`, sondern eine Zusage, auf die andere Code bauen kann.

**Zusatz `unique_ptr` statt eigener Move-Operationen:** Geht, aber nicht
direkt mit einem `int`. `std::unique_ptr<T, D>` verwaltet `D::pointer`, und
der muss sich wie ein Zeiger verhalten (Anforderung *NullablePointer*: mit
`nullptr` vergleichbar und daraus konstruierbar). Ein `int` erfüllt das
nicht. Möglich ist eine kleine Hülle `struct Fd { int v = -1; ... }` mit
den nötigen Operatoren als `pointer`-Typ des Deleters. Das sind etwa so
viele Zeilen wie die beiden Move-Operationen und schwerer zu lesen. Für
`int`-Deskriptoren ist eine eigene Handle-Klasse die übliche Lösung. Für
Ressourcen, die schon ein Zeiger sind (`FILE*`, Windows-`HANDLE` ist
`void*`), ist `unique_ptr` mit Deleter einfacher, siehe Baustein 01.

## Beispiel c-pool-deleter

Das ist Übung A aus der Deleter-Fassung. Antworten, Ausgabe und
Erläuterung je Schritt stehen dort:
[`03-deleter.md`](03-deleter.md), Abschnitt „Übung A“.

Kurzfassung für die Durchführung: Schritt 1 und 3 werden meist richtig
getippt. Schritt 4 und 5 fast nie: `reset` tauscht nur den Zeiger, nie den
Deleter, und `a` hat seit dem Move in Schritt 1 einen Deleter auf `X`,
weil die Move-Zuweisung den Deleter mitübernimmt und die Quelle ihren
behält. Am Ende geht ein Puffer von `Y` an `X`.

Dort stehen auch die Fragen F1 bis F9, die Übungen B bis D und die
Stolpersteine zum Deleter. Der Code zu B bis D liegt unter
[`03-deleter-code/`](03-deleter-code/).

## Diskussionspunkte (Trainer)

**„Wir haben Move nie gebraucht.“** Dann hat das Projekt entweder keine
Ressourcen in Containern, oder es hält sie über Zeiger. Nachfragen, wie ein
nicht kopierbarer Typ bei ihnen zurückgegeben wird. Die Antwort ist fast
immer ein Out-Parameter (02) oder `new` (01).

**„Woher weiß ich, ob mein Typ verschoben oder kopiert wird?“** Zählen wie
in a, oder `static_assert` mit den Traits aus `<type_traits>`. Eine
Warnung, die sicher anschlägt, gibt es bei GCC und MSVC nicht.

**„Rule of Five ist fehleranfällig.“** Ja. Deshalb soll sie nur in kleinen
Handle-Klassen vorkommen, die genau eine Ressource halten und sonst nichts
tun. Diese Klassen sind kurz genug, um sie im Review vollständig zu lesen,
und mit `static_assert` abgesichert. Alles andere ist Rule of Zero.

**Ältere Toolchains:** Move-Semantik, `= delete`, `noexcept` und
`<type_traits>` sind C++11. `std::exchange` ist C++14; unter C++11 zwei
Zeilen. Wer noch einen C++03-Compiler im Zoo hat, kann keines davon
benutzen. Dann bleibt der C++98-Stil aus `start/`, und die Übung ist das
Argument, warum sich der Umstieg lohnt.
