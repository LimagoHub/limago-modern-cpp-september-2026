# 08-undefined-behavior — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/08-undefined-behavior/README.md`](../examples/08-undefined-behavior/README.md)
und [`exercises/08-undefined-behavior/task.md`](../exercises/08-undefined-behavior/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux, jeweils
`-O0` und `-O2`, mit den angegebenen Ausgaben; `after` und `solution`
warnungsfrei mit `-Wall -Wextra -Wpedantic` und ohne Befund mit
`-fsanitize=address,undefined`. Die `before`-Fassungen und `start`
übersetzen mit `-std=c++98`. Die `godbolt/`-Paare mit GCC 13.3 `-O2`
verglichen. Auf dem Trainerrechner (Windows) geprüft: welche Sanitizer
MinGW-GCC 13.1, GCC 15.2 und MSVC 19.41 mitbringen (Tabelle in der
Teilnehmerfassung). Nicht geprüft: die Beispiele selbst mit MinGW-GCC 13.1
und MSVC, die Presets `mingw-ubsan` und `msvc-asan` im CMake-Lauf.*

## Einordnung und Zeit

Baustein 08 ist der zweite Block an Tag 4, nach 07. Er ist der
Skeptiker-Block und darf nicht ans Ende gequetscht werden. Geschätzt, nicht
gemessen:

| Teil | Minuten |
|---|---|
| a-signed-overflow | 20 |
| b-strict-aliasing | 20 |
| c-lifetime | 15 |
| godbolt, live im Compiler Explorer | 25 |
| Werkzeuge, Presets zeigen | 15 |
| Übung 08 mit Nachbesprechung | 45 |
| Diskussion | 15 |

Gut zweieinhalb Stunden. Wenn es eng wird, die Übung kürzen, nicht godbolt:
Der Kostenvergleich ist das, was die Skeptiker überzeugt oder nicht.

**Vorbereitung:** Die fünf `godbolt/`-Paare vorher im Compiler Explorer
anlegen und die Links (Short Links) bereithalten. Live tippen kostet Zeit
und geht vor Publikum gern schief. Für die Beispiele beide Builds
(`mingw-debug`, `mingw-release`) vorher bauen, damit man nur noch umschaltet.

## Beispiel a-signed-overflow

**Frage: Wie viele Überlaufprüfungen dieser Form gibt es in eurem Code,
und mit welcher Optimierungsstufe wird ausgeliefert?**

Keine Zahl erwartet. Die zweite Hälfte der Frage ist die wichtigere:
Häufig wird mit `-O0` oder `-Og` getestet und mit `-O2` oder `-Os`
ausgeliefert, und dann ist der getestete Build nicht der ausgelieferte.

Was zu besprechen ist:

- Der Mechanismus: Für `int` darf der Compiler `a + b < a` zu `b < 0`
  umformen, weil für ihn `a + b` mathematisch rechnet. Bei `len = 10` ist
  das falsch, also fällt der Zweig weg. Im Compiler Explorer sieht man bei
  `-O2`, dass in `add` kein Vergleich mit `total_` mehr steht.
- GCC formt den Ausdruck schon im Frontend um, wenn er in einem einzigen
  Ausdruck steht (`return a + b < a;`), dann auch bei `-O0`. In `before`
  steht die Summe deshalb in einer eigenen Variablen, damit der
  Unterschied zwischen den Builds sichtbar ist. Wer fragt, warum der Code
  so umständlich aussieht: genau deshalb, und das ist selbst eine Lehre.
- `-fsanitize=undefined` meldet `signed integer overflow: 2147483642 + 10
  cannot be represented in type 'int'` (geprüft unter Linux). Mit dem
  Preset `mingw-ubsan` bricht das Programm stattdessen mit 0xC000001D ab.
- `unsigned` ist die Ausnahme: Überlauf ist definiert. Wer Tickzähler hat,
  nimmt `uint32_t` und rechnet `now - start`.
- GCC und Clang haben `__builtin_add_overflow`, nicht standardisiert. C23
  hat `ckd_add` in `<stdckdint.h>`. C++26 bringt Sättigungsarithmetik
  (`std::add_sat`); ob `ckd_add` auch in C++ kommt, weiß ich nicht sicher.
  Nur erwähnen, wenn gefragt.

## Beispiel b-strict-aliasing

**Frage: Wo in eurem Protokollcode wird ein Puffer über `reinterpret_cast`
oder einen C-Cast als anderer Typ gelesen?**

Erwartbar: überall. Die ehrliche Antwort auf den Einwand „das hat immer
funktioniert“: Meistens funktioniert es, weil zwischen Schreiben und Lesen
ein Funktionsaufruf oder ein `volatile` steht oder weil der Compiler den
Zusammenhang nicht sieht. Ein Beweis ist das nicht.

Was zu besprechen ist:

- Die Regel (C++ [basic.lval]): Auf ein Objekt darf nur über seinen
  eigenen Typ, eine vorzeichenvariante davon oder über `char`, `unsigned
  char`, `std::byte` (C++17) zugegriffen werden. `uint32_t*` und `float*`
  zeigen für den Compiler deshalb nie auf dasselbe.
- Im Compiler Explorer bei `-O2`: `stamp` speichert `0xA5A5A5A5`, speichert
  den `float` und gibt die Konstante zurück. Ein Ladebefehl fehlt.
- **Kein Werkzeug findet das zuverlässig.** UBSan nicht, ASan nicht.
  `-Wall` warnt nicht (`-Wstrict-aliasing=3` ist die Voreinstellung und
  zu vorsichtig), `-Wstrict-aliasing=2` warnt an der Umwandlung in `main`.
  Das ist ehrlich zu sagen: Hier hilft nur die Regel.
- `memcpy` ist der standardkonforme Weg und kostet nichts, das zeigt
  `godbolt/05-float-bits`. Unions zum Umdeuten (`union { uint32_t u; float
  f; }`) sind in C erlaubt, in C++ nach Standard nicht. GCC garantiert sie
  als Erweiterung. Das ist die Frage, die kommt.
- `-fno-strict-aliasing`: Der Linux-Kernel baut so. Ein Projekt kann sich
  dafür entscheiden, dann muss es aber im Build stehen und für jeden
  Compiler gelten.

## Beispiel c-lifetime

**Frage: Wo gebt ihr Referenzen zurück, „damit nichts kopiert wird“? Wie
groß ist das, was dabei nicht kopiert wird?**

Antwort: oft bei Gettern und Hilfsfunktionen, und oft für `int`, Zeiger
oder kleine Strukturen. Ein `int` per Referenz zurückzugeben ist nicht
billiger als per Wert, sondern teurer: Die Referenz ist ein Zeiger, und der
Aufrufer muss nachladen. Die Verbindung zu 02 herstellen: Rückgabe per Wert
kostet meist nichts.

Was zu besprechen ist:

- Die Lebensdauer eines Temporärobjekts endet am Ende des vollständigen
  Ausdrucks. Die Ausnahme: Bindet man es *direkt* an eine `const&`, lebt
  es so lange wie die Referenz. Über eine Funktion hindurch gilt das nicht,
  und genau das passiert hier.
- Feinheit, falls jemand nachfragt: `const int& r = read_limits().hi;`
  ist korrekt. Bindet die Referenz direkt an einen Member eines
  Temporärobjekts (Member-Zugriff ohne Funktionsaufruf dazwischen),
  verlängert das die Lebensdauer des ganzen Temporärobjekts
  ([class.temporary]; die Verlängerung für Subobjekte steht schon in
  C++11, eindeutig als direkte Bindung geregelt erst seit C++17; GCC
  verhält sich in allen Modi gleich). Mit GCC 11 bei -O2 und ASan geprüft:
  Ausgabe 20, keine Meldung. Erst der Weg über eine Funktion, die eine
  Referenz zurückgibt, bricht die Verlängerung, denn der Compiler sieht an
  der Aufrufstelle nicht, worauf die zurückgegebene Referenz zeigt. Im
  Seminar nur auf Nachfrage; die Regel „direkt gebunden ja, über eine
  Funktion nein“ ist zu fein, um sich darauf zu verlassen.
- GCC 13 warnt mit `-Wdangling-reference` (in `-Wall`), geprüft. Die
  Warnung ist eine Heuristik und meldet auch Fälle, die korrekt sind.
- ASan unter Linux meldet `stack-use-after-scope`, geprüft. MSVC ASan
  sollte dasselbe melden, nicht geprüft.
- Derselbe Fehler mit `std::max` steht in der Übung. Er ist häufiger, als
  man denkt.

## godbolt

Live zeigen, Ergebnis-Tabelle steht in `godbolt/README.md`. Reihenfolge
nach Wirkung auf die Gruppe: 04 (identisch, sofort überzeugend), 01
(`unique_ptr`, der Gutpfad ist befehlsgleich), 03 (Algorithmus), 02 (der
Compiler rechnet alles aus), 05 (die korrekte Fassung kostet nichts).

Was die Skeptiker sagen werden:

- *„Bei `-O0` sieht das anders aus.“* Stimmt, und das gehört gesagt. Bei
  `-O0` erzeugt `unique_ptr` Aufrufe von `get`, `operator bool`, dem
  Destruktor und dem Deleter. Wer Debug-Builds ausliefert, bezahlt das.
  Gegenfrage: Wer liefert `-O0` aus? Mit `-Og` (GCC) ist das meiste schon
  weg, nicht geprüft für alle Paare.
- *„Bei MSVC ist es anders.“* Im Compiler Explorer umschalten. Nach meinem
  Kenntnisstand ist das Ergebnis vergleichbar, geprüft habe ich es nicht.
- *„Das sind Spielzeugbeispiele.“* Ja. Die Einladung: ein Stück eigenen
  Code mitbringen und in der Pause vergleichen.

## Werkzeuge und Presets

Befund auf dem Trainerrechner (2026-12-12), gekürzt:

- MinGW-GCC 13.1 (Qt) und 15.2 (CLion): weder `libasan` noch `libubsan`.
  `-fsanitize=address` scheitert am Linker. `-fsanitize=undefined` nur
  mit `-fsanitize-undefined-trap-on-error`, dann Absturz mit 0xC000001D
  ohne Meldung.
- MSVC 19.41: `/fsanitize=address` funktioniert und meldet mit Datei und
  Zeile. Die Laufzeit-DLL muss im `PATH` liegen, sonst startet das
  Programm nicht (0xC0000135).
- Clang gibt es auf dem Rechner nur als llvm-mingw 17 im Qt-Verzeichnis.
  Dort meldet UBSan im Klartext, ASan stürzt beim Start ab. Nach
  CLAUDE.md ist Clang nicht Teil des Kurses. Falls du das ändern willst:
  Das wäre der einfachste Weg zu UBSan mit Meldung unter Windows.

Für Teilnehmer ohne Laufzeitbibliotheken auf dem Zielsystem ist der
Trap-Modus das realistischere Modell: Er braucht keine Bibliothek, und ein
Absturz an der richtigen Stelle ist mehr wert als ein stilles falsches
Ergebnis.

Die Presets stehen in `templates/CMakePresets.json` und damit in jedem
Teilprojekt. Nicht geprüft ist, ob `msvc-asan` mit Ninja ohne weitere
Linkeroptionen baut. Nach meinem Kenntnisstand bringen die Objektdateien
die nötigen Bibliotheken selbst mit (`/INFERASANLIBS`).

## Übung 08

Lösung: [`exercises/08-undefined-behavior/solution/main.cpp`](../exercises/08-undefined-behavior/solution/main.cpp).

Ausgabe von `start` mit `mingw-release` (GCC 13.3, Linux, `-O2`):

```text
Zaehler weitergezaehlt: ja, Stand -2147483249 (erwartet nein, 2147483547)
Telegramm: 0x5A5A5A5A (erwartet 0x40000000)
Grenzwert: 0 (erwartet 30), history[7] = 7
```

Die drei Ursachen: Überlaufprüfung nach der Addition (signed overflow),
Wort über `float*` beschrieben und über `uint32_t*` gelesen (strict
aliasing), `const int&` auf das Ergebnis von `std::max` mit einem
temporären Argument (lifetime).

Zu den Schritten:

- Schritt 2: GCC meldet `-Wdangling-reference` und
  `-Wdangling-pointer` für den Grenzwert, nichts für die beiden anderen.
  Mit `-Wstrict-aliasing=2` kommt die Warnung für die Umwandlung in `main`
  dazu.
- Schritt 3: `mingw-ubsan` bricht in `Uptime::advance` ab. Die anderen
  beiden findet UBSan nicht. Mit MSVC ASan sollte der Grenzwert gefunden
  werden, nicht geprüft.
- Schritt 4: Wer `encode` mit `memcpy` repariert, aber den Parameter
  `float*` behält, hat nichts gewonnen. Ziel ist: ein Typ für den Slot.

Zu den Zusatzfragen:

- Als freie Funktion mit Referenzparameter liefert die alte Prüfung mit
  GCC 13.3 `-O2` das richtige Ergebnis, geprüft. Der Compiler hat die
  Konstanten ausgerechnet, statt die Annahme zu nutzen. Daraus folgt: Ein
  Test, der durchläuft, beweist bei undefined behavior nichts. Das ist der
  wichtigste Satz der Übung.
- In `encode` gibt es bei `-O2` keinen Ladebefehl: `mov DWORD PTR [rdi],
  0x5A5A5A5A`, `mov eax, 0x5A5A5A5A`, `movss` für den `float`, `ret`.

## Diskussion

**„Ich weiß doch, was der Compiler daraus macht.“** Nicht bestreiten, dass
die Teilnehmer ihren Compiler kennen. Zeigen, dass das Wissen an Version,
Optimierungsstufe und Nachbarcode hängt: Beispiel a und die Zusatzfrage
der Übung. Der Satz, der trägt: Undefined behavior ist kein „macht etwas
Unerwartetes“, sondern „hat keine Bedeutung“.

**„Das sind doch akademische Fälle.“** Alle drei kommen in Treiber- und
Protokollcode vor: Überlaufprüfungen nach der Addition, Puffer über
umgedeutete Zeiger, Referenzen auf Rückgabewerte. Der berühmte Fall aus
der Praxis ist der Linux-Kernel, der deshalb mit `-fno-strict-aliasing`
und `-fno-strict-overflow` baut (nach meinem Kenntnisstand, nicht in den
aktuellen Makefiles nachgesehen).

**Brücke zu 09:** Ein data race ist seit C++11 ebenfalls undefined
behavior. Dieselbe Logik: Der Compiler darf annehmen, dass es nicht
passiert.

## Für die Nachbereitung

- Konzeptheft: Kapitel „Undefined Behavior und Werkzeuge“, dazu der
  Einwand „Ich weiß doch, was der Compiler daraus macht“.
