# 02-value-semantics — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/02-value-semantics/README.md`](../examples/02-value-semantics/README.md)
und [`exercises/02-value-semantics/task.md`](../exercises/02-value-semantics/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, warnungsfrei und mit der
angegebenen Ausgabe. Nicht geprüft: MinGW-GCC 13.1 und MSVC.*

## Einordnung und Zeit

Baustein 02 ist der zweite Block an Tag 1, direkt nach 01. Geschätzt, nicht
gemessen: 20 Minuten Beispiele, 30 Minuten Übung mit Nachbesprechung,
10 Minuten Diskussion.

Move kommt erst in 03. Wenn die Frage kommt, warum `return s;` nicht kopiert:
„Der Compiler darf die Kopie weglassen, und in 03 sehen wir, was er tut,
wenn er es nicht darf.“ Nicht weiter ausführen.

## Beispiel a-out-param

**Frage: Wo steht in `before`, wie `s` vor dem Aufruf aussehen muss?**

Antwort: Nirgends. Die Vorbedingung „`min` auf den größten Wert, `max` auf
den kleinsten, `sum` und `count` auf 0“ steht nur im Kopf dessen, der die
Funktion geschrieben hat. Der erste Aufrufer hat es richtig gemacht, der
zweite Aufruf derselben Stelle nicht mehr.

Ausgabe `before`:

```text
Block 1: min=11 max=15 mittel=13
Block 2: min=11 max=23 mittel=17
```

Richtig für Block 2 ist `min=20 max=23 mittel=21`, wie in `after`.

Was zu besprechen ist:

- Die Vorbelegung ist Teil der Berechnung, nicht Teil des Aufrufs. In
  `after` steht sie in der Funktion, also genau einmal.
- `const Stats s1` beim Aufrufer: Das Ergebnis kann nachträglich nicht mehr
  verändert werden. Mit einem Out-Parameter geht das grundsätzlich nicht,
  weil der Aufrufer das Objekt vor dem Aufruf anlegen muss.

## Beispiel b-shared-buffer

**Frage: Was passiert in `before`, wenn die Warteschlange länger lebt als der
Empfangspuffer?**

Antwort: Dann zeigen die Frames auf Speicher, der nicht mehr existiert, und
jeder Zugriff ist undefined behavior. Im Beispiel ist `rx_buf` statisch,
deshalb „nur“ der falsche Inhalt. Mit einem Puffer auf dem Stack einer
Empfangsfunktion wäre es ein dangling pointer.

Ausgabe `before`: dreimal `MSG 2`. Ausgabe `after`: `MSG 0`, `MSG 1`,
`MSG 2`, dazu `sizeof(Frame) = 40 Bytes`.

Was zu besprechen ist:

- Niemand hat in `before` eine Kopie hingeschrieben. `queue[i] = Frame{rx_buf,
  n}` kopiert einen Zeiger, und das sieht genauso harmlos aus wie das
  Kopieren eines Werts. Genau darin liegt der Fehler.
- In `after` kostet jeder Frame 40 Bytes statt 16. Für drei Frames sind das
  72 Bytes mehr, und der Code ist korrekt. Die Frage an die Gruppe ist, wann
  das zu viel ist. Bei Frames von 1500 Bytes in großer Zahl kann es zu viel
  sein, dann ist die Antwort aber ein Pool mit Besitzer (Baustein 01), nicht
  ein geteilter Puffer.
- `std::array` (C++11) ist ein Wert: Kopieren, Zuweisen und Übergeben
  funktionieren wie bei einem `struct`. Ein C-Array als Member hätte
  dieselbe Wirkung, aber `std::array` lässt sich auch einzeln zurückgeben
  und vergleichen. Ausführlicher in 07.

## Beispiel c-copy-count

**Frage: Wie viele Kopien erwartest du bei `Probe b = make_named();`?**

Antwort: Keine, aber nicht garantiert. Ergebnisse mit GCC 13.3:

| Zeile | normal (`-O0` und `-O2`) | `-fno-elide-constructors`, C++17 | `-fno-elide-constructors`, C++14 |
|---|---|---|---|
| `Probe a = make_unnamed();` | 0 Kopien | 0 | 2 |
| `Probe b = make_named();` | 0 | 1 | 2 |
| `by_value(b);` | 1 | 1 | 1 |
| `by_cref(b);` | 0 | 0 | 0 |
| `a = make_named();` | 0 Kopien, 1 Zuweisung | 1 Kopie, 1 Zuweisung | 1 Kopie, 1 Zuweisung |

Was die Tabelle zeigt:

- `make_unnamed` gibt ein unbenanntes Objekt zurück. Seit C++17 ist das
  keine Kopie, die weggelassen wird, sondern es gibt gar kein Zwischenobjekt
  (garantierte copy elision). Deshalb ändert `-fno-elide-constructors` unter
  C++17 nichts, unter C++14 schon.
- `make_named` gibt ein benanntes Objekt zurück. Das Weglassen (NRVO) ist
  erlaubt, nicht vorgeschrieben. GCC macht es auch ohne Optimierung.
- Übergabe per Wert kopiert, Übergabe per `const&` nicht. Das ist der Fall,
  den die Teilnehmer meist im Kopf haben, wenn sie „Kopieren ist teuer“
  sagen. Er ist richtig, betrifft aber Eingaben, nicht Ergebnisse.
- Die Zuweisung `a = make_named();` ist immer eine Zuweisung, weil `a`
  schon existiert. `Probe` hat einen selbst geschriebenen Kopierkonstruktor,
  dadurch gibt es keine impliziten Move-Operationen. Mit ihnen wäre es eine
  Move-Zuweisung. Das ist der Übergang zu 03.

Zum Vorführen: im Compiler Explorer mit `-std=c++17 -O2` und dann mit
`-fno-elide-constructors`, oder lokal mit dem Preset `mingw-release` und
dem Flag über `CMAKE_CXX_FLAGS`. MSVC hat keine Entsprechung zu
`-fno-elide-constructors`. Ob MSVC im Debug-Build NRVO macht, habe ich nicht
geprüft. Nach meinem Kenntnisstand, nicht geprüft: MSVC macht NRVO
klassisch nur mit Optimierung, seit Visual Studio 2022 17.4 lässt es sich mit
`/Zc:nrvo` auch ohne Optimierung einschalten.

## Übung: Lösung

*Nur Trainerfassung. Im Repo unter `solution/`, wird nicht ausgeteilt.*

### Die beiden Fehler in `start`

Ausgabe `start`:

```text
Kanal 1: gain=4 offset=25 bereich=[-4000, 16000]
Kanal 2: gain=1 offset=25 bereich=[-1000, 1000]
```

1. **Aliasing in `scale_range`.** `main` ruft `scale_range(c.range, c.gain,
   c.range)` auf, `in` und `out` sind Referenzen auf dasselbe Objekt. Die
   `const` an `in` schützt nichts, sie verbietet nur das Schreiben über `in`.
   Die zweite Zeile liest `in.lo`, nachdem die erste Zeile es über `out.lo` schon
   überschrieben hat: `hi = -4000 + (1000 - (-4000)) * 4 = 16000`. Bei Kanal 2
   mit Faktor 1 fällt es nicht auf, weil sich `lo` nicht ändert.
2. **Unvollständige Belegung in `make_channel`.** Bei `gain == 1` wird
   `offset` nicht geschrieben. Kanal 2 erbt die 25 von Kanal 1, weil `main`
   dieselbe Variable wiederverwendet. Wäre Kanal 2 zuerst konfiguriert
   worden, hätte `offset` einen unbestimmten Wert gehabt, und das Lesen wäre
   undefined behavior.

Beide Fehler sind Verträge, die nicht in der Signatur stehen: „`in` und
`out` dürfen nicht dasselbe Objekt sein“ und „`out` muss vorher vollständig
belegt sein“.

### Lösung

Code: [`exercises/02-value-semantics/solution/main.cpp`](../exercises/02-value-semantics/solution/main.cpp).

```cpp
auto scale_range(const Range& in, int factor) -> Range {
    Range out{};
    out.lo = in.lo * factor;
    out.hi = out.lo + (in.hi - in.lo) * factor;   // unveraendert
    return out;
}

auto make_channel(int id, int gain) -> Channel {
    return Channel{id, gain, gain != 1 ? 100 / gain : 0, Range{-1000, 1000}};
}

auto with_scaled_range(Channel c) -> Channel {
    c.range = scale_range(c.range, c.gain);
    return c;
}

const Channel c1 = with_scaled_range(make_channel(1, 4));
```

Was an der Lösung zu besprechen ist:

- **Zusatz 1:** Die Formel ist unverändert und trotzdem richtig, weil `out`
  ein lokales Objekt ist. Es kann nicht mit `in` zusammenfallen. Das
  Ergebnis wird erst nach der Berechnung an `c.range` zugewiesen.
- **Zusatz 2:** `Channel{id, gain, offset}` ohne `range` ergibt mit GCC
  `-Wextra` die Warnung `missing initializer for member 'Channel::range'
  [-Wmissing-field-initializers]` (geprüft). Das fehlende Feld wird trotzdem
  mit 0 belegt, es ist also kein undefined behavior. In der alten Fassung
  hätte der Compiler zum fehlenden `offset` nichts gesagt, auch mit `-O2`
  nicht (geprüft). Lässt man ein Feld in der Mitte weg, verschieben sich die
  folgenden Werte, und das ergibt meist einen Typfehler. Benannte
  Initialisierer (`.offset = 0`) gibt es erst ab C++20.
- `with_scaled_range` nimmt `Channel` per Wert, ändert die Kopie und gibt
  sie zurück. Mit einem Kopierzähler gemessen (GCC 13.3, `-O2`): eine Kopie
  pro Kanal, beim `return c;`, weil ein Parameter nicht per NRVO
  weggelassen werden kann. Bei 20 Bytes ist das bedeutungslos. Die Frage
  aus den Diskussionspunkten der Übung zielt darauf.
- `print(const Channel&)` statt `print(const Channel*)`: Ein Zeiger erlaubt
  `nullptr`, eine Referenz nicht. Wer nichts Optionales meint, nimmt die
  Referenz.

**Typische Lösungen aus der Gruppe, mit Bewertung:**

- *`scale_range` mit lokaler Kopie von `*in`, aber weiter mit Out-Parameter:*
  behebt den Fehler, lässt den Vertrag aber stehen. Nachfragen, ob der
  Aufrufer jetzt wissen muss, dass Aliasing erlaubt ist.
- *`memset(out, 0, sizeof *out)` am Anfang von `make_channel`:* behebt
  Fehler 2, ist aber wieder Disziplin. Beim nächsten Feld, das kein Nullwert
  sein soll, steht man wieder da.
- *`Channel c{};` in `main`:* behebt nur den Fall „erster Aufruf“. Der
  zweite Kanal hätte weiter 25.
- *Alles per Wert, aber `main` behält eine einzige nicht-const Variable `c`:*
  korrekt, aber Schritt 3 nicht erfüllt. Fragen, was `const` hier sichert.

## Stolpersteine, Ergänzungen für den Trainer

- **ABI unter Windows:** Bei MinGW-w64 und MSVC auf x64 (Microsoft-x64-ABI)
  wird ein `struct` nur dann im Register zurückgegeben, wenn es 1, 2, 4 oder
  8 Bytes groß ist. Größere Ergebnisse legt der Aufrufer an und übergibt
  einen versteckten Zeiger. Unter Linux (System-V-ABI) passen bis zu
  16 Bytes in Register. Das heißt: Bei `Stats` (unter Windows 16 Bytes, weil `long` dort 4 Bytes hat) erzeugt der
  Compiler unter Windows im Kern denselben Code wie für den Out-Parameter.
  Nur der Vertrag ist ein anderer. Gutes Argument für Skeptiker, im Compiler
  Explorer mit „x86-64 gcc“ und „x64 msvc“ nebeneinander zeigen. Die
  ABI-Regeln sind aus dem Gedächtnis, nicht im Compiler Explorer geprüft.
- **Referenz auf lokales Objekt:** `-Wreturn-local-addr` ist bei GCC ohne
  weitere Flags aktiv. Bei MSVC ist es C4172, Stufe 1.
- **`const`-Rückgabetyp:** Die Begründung (verhindert Move) braucht 03.
  In 02 nur als Regel nennen und auf 03 verweisen.

## Diskussionspunkte, Hinweise für den Trainer

- „Kopieren ist teuer“ kommt sicher. Nicht abstreiten, sondern unterscheiden:
  Eingaben per `const&`, Ergebnisse per Wert, Daten im Objekt per Wert. Dann
  `c-copy-count` laufen lassen.
- „Out-Parameter sind bei uns Konvention“: Oft steckt eine
  Codierrichtlinie dahinter. Nicht in eine Richtliniendiskussion abbiegen,
  sondern fragen, welchen Fehler die Konvention verhindern soll.
- Wer nach Fehlerrückgabe fragt: auf 05 verweisen. Kein `std::optional`
  vorziehen, das ist C++17 und gehört ins Delta.
