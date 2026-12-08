# 04-types-invariants — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/04-types-invariants/README.md`](../examples/04-types-invariants/README.md)
und [`exercises/04-types-invariants/task.md`](../exercises/04-types-invariants/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, warnungsfrei und mit der
angegebenen Ausgabe; die Lösung der Übung zusätzlich mit `-std=c++14`. Jede
als Kommentar eingetragene Fehlerzeile einzeln einkommentiert: Sie
kompiliert nicht. Über CMake mit dem Preset `mingw-release` (unter Linux mit
dem System-GCC) gebaut. Nicht geprüft: MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 04 ist der zweite Block an Tag 2. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| a-init-method | 15 |
| b-strong-types | 20 |
| c-const-invariant | 20 |
| Übung 04 mit Nachbesprechung | 45 |
| Diskussion | 15 |

Knapp zwei Stunden. Die Diskussion ist hier wichtiger als bei 03, weil
„Getter und Setter“ und „das sind doch nur `int`s“ sicher kommen.

`enum class` taucht im Kundenvorschlag bei 04 und bei 06 auf. Hier geht es
um Typsicherheit (keine Vertauschung, keine stille Umwandlung nach `int`),
in 06 um `enum class` als Ersatz für `#define`-Konstanten. Nicht doppelt
ausführen.

Was bewusst nicht vorkommt: Fabrikfunktionen mit `std::optional` und
Konstruktoren, die scheitern können. Das ist 05. Wenn die Frage kommt (sie
kommt): „Ein Konstruktor ohne Exceptions kann nicht scheitern. Erste
Antwort: Schauen, ob ein Typ den Fehler ganz verhindert, wie bei `Baud`.
Zweite Antwort: morgen.“

## Beispiel a-init-method

**Frage: Wie viele Zustände hat ein `Uart` in `before`, und in wie vielen
davon darf man `send` aufrufen?**

Antwort: Formal `int × int × bool`, also praktisch beliebig viele. Gültig
sind vier: 9600 oder 115200 Baud, 7 oder 8 Datenbits, jeweils mit
`ready_ == true`. In `after` hat `Uart` genau diese vier Zustände, und es
gibt keinen fünften. `send` muss nichts mehr prüfen.

Was zu besprechen ist:

- `ready_` ist ein Zustand, der nur existiert, weil Anlegen und
  Konfigurieren getrennt sind. Mit dem Konstruktor verschwindet er.
- Der Rückgabewert von `init` wurde ignoriert. Seit C++17 gibt es dafür
  `[[nodiscard]]`, und GCC warnt dann standardmäßig. Hinweis, nicht
  vertiefen: Das ist C++17 und gehört ins Delta.
- `send` ist in `after` `const`, und die beiden Ports sind `const`. Das ist
  der Übergang zu c.
- Warum kein Standardkonstruktor? Weil es keinen sinnvollen
  Standardzustand gibt. Wer `Uart` in einem Array ohne Startwerte anlegen
  will, fragt nach einem. Antwort: `std::array<Uart, 2> ports{{ {…}, {…} }};`
  oder bei späterer Konstruktion `std::optional<Uart>` (C++17). Nicht
  vertiefen.

## Beispiel b-strong-types

**Frage: Was passiert bei `void f(std::chrono::seconds); f(1500ms);`?**

Antwort: Compilefehler. `chrono` wandelt implizit nur verlustfrei um:
Sekunden in Millisekunden ja, Millisekunden in Sekunden nein, weil dabei
abgeschnitten würde. Wer es will, schreibt
`std::chrono::duration_cast<std::chrono::seconds>(1500ms)` und bekommt
1 Sekunde, sichtbar im Code. Geprüft mit GCC 13.3.

Was zu besprechen ist:

- `std::chrono` ist das Vorbild aus der Standardbibliothek für einen
  starken Typ: Einheit im Typ, Umrechnung durch den Compiler, `count()` als
  bewusster Ausgang in die `int`-Welt.
- `Channel` und `Gain` sind die einfachste Form eines starken Typs: ein
  `struct` mit einem Member und `explicit`-Konstruktor. Sie haben keine
  Operatoren. Rechnen geht über `.value`, und das ist meist richtig, weil
  man mit Kanalnummern nicht rechnet.
- Kosten: keine. Auf x86-64 unter Linux (GCC 13, `-O2`) erzeugt
  `f(Channel, Gain)` denselben Code wie `f(int, int)`. Unter MSVC und der
  Microsoft-x64-ABI nicht nachgesehen.
- Bibliotheken für starke Typen gibt es (z. B. `type_safe`, NamedType).
  Für den Kurs reicht das `struct`. Wer eine Vorlage will: ein Template
  `Strong<T, Tag>` mit einem leeren Tag-Typ. Das ist 06.

Erfahrungsgemäß (meine Einschätzung, nicht erprobt mit dieser Gruppe) ist
`chrono` der Teil von 04, den Skeptiker am schnellsten übernehmen, weil die
Einheitenfehler jeder kennt.

## Beispiel c-const-invariant

**Frage: Ist `adjust` ein Setter?**

Antwort: Es setzt einen Wert, aber es ist kein Setter im Sinne von „Feld
hinter Funktion“. `set_point(i, v) { raw_[i] = v; }` nimmt jeden Wert an und
schützt nichts, es ist ein öffentliches Feld mit mehr Schreibarbeit.
`adjust` hat eine Vorbedingung, prüft sie und lehnt ab. Der Name sagt, was
fachlich passiert, nicht welches Feld sich ändert.

Was zu besprechen ist:

- Der Fehler in `before` ist nicht der Getter, sondern dass er einen
  schreibbaren Zeiger herausgibt. Ein `const int*` hätte gereicht.
- `print(Calibration&)` in `before`: Weil `size()` nicht `const` ist, kann
  `print` keine `const`-Referenz nehmen. Das pflanzt sich fort: Wer einmal
  `const` weglässt, zwingt alle Aufrufer, es auch wegzulassen. Deshalb
  `const` von unten nach oben einführen, bei den kleinen Klassen zuerst.
- Die Ausgabe `Segment fuer 250: 1` in `before` ist nicht „ein bisschen
  falsch“: Binäre Suche auf einer unsortierten Folge liefert ein
  beliebiges Ergebnis. Die Invariante ist die Vorbedingung des
  Algorithmus.
- `raw_{100, 200, 300, 400}` im Initialisierer: Array-Member mit
  Initialisierungsliste, C++11. Die übrigen vier Elemente sind 0.

## Übung 04

**Schritt 1, durch Lesen:**

- `led`: `duty_us = 800` direkt ins Feld, Puls länger als Periode,
  Tastgrad 160 %. Verletzt: Puls ≤ Periode.
- `motor`: `init(20, 1)` mit vertauschten Argumenten. Kanal 20 ist
  ungültig, `init` gibt `false` zurück, niemand prüft. Der Ausgang bleibt
  im Zustand des Standardkonstruktors (Kanal 0, Periode 0). Verletzt:
  „vor der Benutzung `init()`“, genauer: erfolgreich `init()`.
- `heater`: `period_us = 1000` direkt ins Feld, `duty_us` bleibt 600. Der
  Tastgrad springt von 30 % auf 60 %. Verletzt ist keine der
  aufgeschriebenen Regeln, sondern die unausgesprochene: Ändert sich die
  Periode, muss der Puls folgen. Gut für die Nachbesprechung: Die
  gefährlichste Regel stand gar nicht im Kommentar.

**Lösung:** [`exercises/04-types-invariants/solution/main.cpp`](../exercises/04-types-invariants/solution/main.cpp).
Ausgabe:

```text
  Kanal 2: Periode 1000 us, Puls 400 us, Tastgrad 40 %
  led: 160 % abgelehnt
  Kanal 1: Periode 500 us, Puls 0 us, Tastgrad 0 %
  Kanal 1: Periode 20 us, Puls 10 us, Tastgrad 50 %
  Kanal 0: Periode 1000 us, Puls 300 us, Tastgrad 30 %
```

Die LED bleibt bei 0 %, weil die Absicht „heller als 100 %“ nicht erfüllbar
ist. Wer `set_duty_percent(100)` schreibt, hat die Aufgabe ebenso richtig
verstanden.

Was in der Nachbesprechung zu zeigen ist:

- **Invariante durch Repräsentation.** Die Lösung speichert den Tastgrad in
  Prozent und berechnet den Puls. Dann kann der Puls nicht länger als die
  Periode sein, und `set_period` muss nichts nachführen. Das ist der
  Zusatz 2. Die Alternative (Puls speichern, in `set_period` nachrechnen)
  ist auch richtig, aber eine Stelle mehr, die man vergessen kann.
- **Kanal:** `enum class PwmChannel` mit vier Werten. Kanal 20 lässt sich
  nicht mehr schreiben. Vertauschen mit der Periode kompiliert nicht.
- **Periode 0:** lässt sich mit `microseconds` nicht verhindern. Die
  Lösung schreibt die Vorbedingung hin und prüft sie mit `assert`, also
  nur im Debug-Build. Das ist ehrlich, aber nicht schön. Alternativen,
  alle mit Nachteilen: auf 1 µs hochsetzen (verschleiert den Fehler), ein
  eigener Typ `Period`, dessen Konstruktor prüft (verschiebt das Problem
  nur), eine Fabrikfunktion mit `std::optional` (C++17, Baustein 05). Diese
  Frage ist die Überleitung zu 05 am nächsten Morgen.
- **`set_duty_percent` gibt `bool` zurück.** Ablehnen statt still
  begrenzen. Ob ein Aufrufer den Rückgabewert prüft, kann man mit
  `[[nodiscard]]` (C++17) erzwingen. Erwähnen, nicht einführen.
- **`report(const PwmOutput&)`** und alle lesenden Funktionen `const`.
- **Größe** (Diskussionsfrage): vorher 16 Bytes (drei `int`, ein `bool`,
  Auffüllung), nachher 24 Bytes, weil `microseconds` ein 64-Bit-Zähler ist.
  Gemessen mit GCC 13.3, x86-64 Linux. Wer 8 Bytes sparen muss, nimmt
  `std::chrono::duration<std::int32_t, std::micro>`. Gute Gelegenheit zu
  zeigen, dass `chrono` den Zählertyp freistellt.

**Typische Fehler in den Lösungen** (erwartet, nicht erprobt):

- Getter und Setter für jedes Feld, `set_duty_us(int)` ohne Prüfung. Dann
  ist die Klasse privat, aber nicht sicherer. Fragen: „Welche Regel prüft
  dein Setter?“
- `init()` bleibt zusätzlich zum Konstruktor stehen, „für die
  Neukonfiguration“. Dann gibt es wieder halbe Zustände. Neukonfiguration
  ist eine Zuweisung: `motor = PwmOutput(PwmChannel::ch1, 40us);`.
- Konstruktor mit `int`-Parametern und Prüfung darin, ohne `enum class`.
  Dann kompilieren vertauschte Argumente wieder, und der Konstruktor muss
  scheitern können.

## Diskussionspunkte (Trainer)

**„Getter und Setter für alles, das ist Objektorientierung.“** Gegenfrage:
„Welche Regel schützt dieser Setter?“ Wenn keine: Dann ist es ein `struct`,
und das darf man auch so schreiben. Kapselung ist kein Selbstzweck, sie
gibt es für Invarianten. Eine Klasse ohne Invariante braucht keine privaten
Member.

**„Mehr Typen heißt mehr Code.“** Stimmt, ein paar Zeilen pro Typ. Die
Zeilen stehen einmal, die Prüfungen, die sie ersparen, an jeder
Aufrufstelle. Und die Fehler aus b werden in keinem Test gefunden, wenn
der Test dieselbe Verwechslung macht.

**„Unsere Register-Strukturen müssen so bleiben.“** Richtig, und das bleibt
auch so. Eine Struktur, die ein Register abbildet, hat keine Invariante.
Die Invariante liegt eine Schicht darüber.

**„Was ist mit Strukturen, die über eine Schnittstelle gehen?“**
(Nachrichten, Telegramme, Dateiformate.) Die bleiben `struct`s mit
öffentlichen Feldern und festem Layout. Beim Empfang werden sie geprüft und
in einen Typ mit Invariante umgewandelt. Das ist die Grenze, an der die
Prüfung hingehört, und dann nur dort.

**Ältere Toolchains:** `enum class`, `std::chrono`, `explicit` bei mehreren
Parametern und Member-Initialisierung mit `{}` sind C++11; die
`chrono`-Literale (`2s`, `500us`) C++14; `[[nodiscard]]` C++17. Unter C++11
schreibt man `std::chrono::seconds(2)` statt `2s`.
