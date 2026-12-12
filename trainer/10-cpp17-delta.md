# 10-cpp17-delta — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/10-cpp17-delta/README.md`](../examples/10-cpp17-delta/README.md)
und [`exercises/10-cpp17-delta/task.md`](../exercises/10-cpp17-delta/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux, `-O2`,
mit den angegebenen Ausgaben; `after` und `solution` warnungsfrei mit
`-Wall -Wextra -Wpedantic`, die Lösung ohne Befund mit
`-fsanitize=address,undefined`. Alle `before`-Fassungen und `start`
übersetzen mit `-std=c++14`. Nicht geprüft: MinGW-GCC 13.1 und MSVC, und
die Versionstabelle in der Teilnehmerfassung (nach Kenntnisstand).*

## Einordnung und Zeit

Baustein 10 ist der zweite Block an Tag 5, nach 09, vor dem Abschluss. Der
Kundenvorschlag nennt `optional`, `string_view`, structured bindings,
`if constexpr` und CTAD. `string_view` kam schon in 07 und wird hier nur
erwähnt. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| Einstieg: Was von C++17 schon da war | 10 |
| a-optional | 15 |
| b-structured-bindings | 15 |
| c-if-constexpr | 15 |
| d-ctad-attributes | 15 |
| Übung 10 mit Nachbesprechung | 40 |
| Toolchain-Tabelle, Diskussion, Abschluss des Kurses | 20 |

Gut zwei Stunden. Der Einstieg ist wichtig: Die Teilnehmer sollen sehen,
dass sie C++17 zum großen Teil schon benutzt haben, ohne dass es als
„C++17-Kapitel“ angekündigt war. Das ist das Argument des Vorschlags
(„Denkschulung, nicht Syntaxschulung“) am eigenen Material.

**Vorbereitung:** Die Versionstabelle mit dem Kunden abgleichen. Der
Vorschlag sagt, die Auswahl werde vorab abgestimmt. Wenn bekannt ist,
welche Toolchains im Einsatz sind, die Tabelle auf diese kürzen.

## Beispiel a-optional

**Frage: Wo liefern eure Funktionen `-1`, `0xFF` oder `nullptr` für „nicht
gefunden“, und wer prüft das?**

Keine feste Antwort. Typische Funde: Index-Suchen, Lesefunktionen für
EEPROM oder Register, Parser. Der Punkt: Der Sonderwert ist ein gültiger
Wert des Typs. `-1` als Index ist nach einer Umwandlung in `size_t` eine
sehr große Zahl, und `array[-1]` übersetzt.

Was zu besprechen ist:

- Verbindung zu 05: Dort war `optional` die Rückgabe einer Fabrikfunktion,
  die scheitern kann. Hier ist es die allgemeine Form.
- `sizeof`: 12 statt 8 Byte für eine Struktur aus zwei `int`, geprüft mit
  GCC 13.3. Kein Heap. Bei `optional<std::uint8_t>` sind es 2 Byte.
- `optional` ist nicht der Ersatz für Fehlercodes. Es sagt „kein Wert“,
  nicht „warum nicht“. Für das Warum gibt es in C++23 `std::expected`; in
  C++17 ein eigenes Ergebnis-Template oder `std::variant<T, Error>`.

## Beispiel b-structured-bindings

Was zu besprechen ist:

- Die Namen sind keine Variablen im üblichen Sinn, sondern Namen für Teile
  eines verborgenen Objekts. Bei `auto` ist dieses Objekt eine Kopie, bei
  `auto&` eine Referenz. Für die Teilnehmer reicht: `const auto&`, wenn man
  nur liest.
- `std::minmax_element` gibt ein `pair` von Iteratoren zurück, `.first` ist
  das Minimum. Mit `auto [lo, hi]` muss man das nicht mehr wissen, aber die
  Reihenfolge muss stimmen. Structured bindings binden nach Position, nicht
  nach Name. `auto [hi, lo]` übersetzt und ist falsch.
- `if` mit Initialisierung gibt es auch für `switch`. Es ist dieselbe Idee
  wie die Laufvariable in der `for`-Schleife.

## Beispiel c-if-constexpr

**Frage: Wo gibt es Makros oder Überladungen, die nur dazu da sind, je nach
Typ etwas anderes zu tun?**

Typische Antworten: Serialisierung, Logging, Registerzugriffe mit
unterschiedlicher Breite. Wer `#if sizeof(...)` versucht hat, weiß, dass
der Präprozessor keine Typen kennt.

Was zu besprechen ist:

- Der `double`-Fall aus der README: Im `before` wird `1.5` still in die
  `float`-Überladung umgewandelt, geprüft mit GCC 13.3. Das ist kein
  Fehler von tag dispatch an sich, sondern von Überladungen mit
  konkretem Typ. Es zeigt aber, dass vier Funktionen mehr Stellen für
  Überraschungen haben als eine.
- `static_assert(sizeof(T) == 0, ...)` im letzten `else`: Das ist die
  übliche Schreibweise und funktioniert mit GCC und MSVC. Formal war ein
  `static_assert`, das für keinen Typ erfüllbar ist, bis C++20
  „ill-formed, no diagnostic required“. C++23 hat das ausdrücklich erlaubt
  (P2593). Für die Teilnehmer nicht vertiefen, aber nicht als „sauber seit
  C++17“ verkaufen.
- Verbindung zu 06: Dort stand `std::forward` und Templates. `if constexpr`
  ist das Werkzeug, mit dem Templates lesbar bleiben.

## Beispiel d-ctad-attributes

Was zu besprechen ist:

- `inline`-Variablen lösen ein echtes Problem: Eine `static const`-Variable
  im Header gibt es in jeder Übersetzungseinheit einmal. Bei `int` egal,
  bei einer Tabelle nicht. `inline constexpr` gibt es einmal im Programm.
  Für `constexpr`-Membervariablen einer Klasse ist `inline` seit C++17
  automatisch.
- `[[nodiscard]]` ist der Punkt mit der größten Wirkung. Die zusätzliche
  Ausgabezeile in `after` ist kein Versehen, sondern das Ergebnis: Der
  Compiler hat einen ignorierten Fehlercode gemeldet. GCC warnt mit
  `-Wunused-result` (Standard), geprüft. MSVC meldet C4834 (nach
  Kenntnisstand).
- CTAD-Falle mit `std::array`: Teilnehmer probieren es aus. `std::array
  frame{0x02, 0x41, 0x03}` übersetzt, ist aber `array<int, 3>`, 12 Byte
  statt 3.

## Übung 10

Lösung: [`exercises/10-cpp17-delta/solution/main.cpp`](../exercises/10-cpp17-delta/solution/main.cpp).

Zu den Schritten:

- Schritt 1: Häufiger Fehler ist `h.kind` statt `h->kind`. Der Compiler
  meldet das deutlich.
- Schritt 3: Wer `std::pair` behält und nur `auto [kind, count] =` schreibt,
  hat den Schritt halb gemacht. Die Struktur `Top` mit benannten Membern
  ist der eigentliche Gewinn; die structured bindings lesen sie dann.
- Schritt 4: `per_kind_{{0, 0, 0}}` wird `per_kind_{}`. `std::lock_guard
  lock{m_};` ohne Template-Argument.

Zu den Zusatzfragen:

- `[[nodiscard]]` an `parse_header`: keine Warnung, alle Aufrufe werten aus.
  Das ist auch eine Antwort: Das Attribut kostet nichts, wo der Code schon
  stimmt.
- `put_be(..., 1.5)`: In `start` eine lange Fehlermeldung aus
  `<type_traits>` (`make_unsigned` für `double`). In der Lösung mit
  `static_assert` eine Zeile mit eigenem Text. Beides geprüft mit GCC 13.3.
- Mit `-std=c++14` gehen noch durch: nichts aus den Schritten 1 bis 4,
  außer der Struktur `Top` an sich. Ausnahme: `[[nodiscard]]` und
  `[[fallthrough]]` akzeptiert GCC 13.3 auch im C++14-Modus, ohne Warnung,
  selbst mit `-Wpedantic` (geprüft). Ältere Compiler müssen das nicht.

## Diskussion

**„Unser Compiler kann nur C++14.“** Den Kurs nicht kleinreden. Von den
fünf Tagen hängt nur dieser Block an C++17. `optional` lässt sich für C++14
nachbauen, wie `Span` in 07; es gibt auch fertige Implementierungen, die
eine Prüfung durch die Qualitätssicherung brauchen.

**Abschluss des Kurses:** Zurück zum roten Faden. Lebensdauer und
Eigentümerschaft im Typsystem statt in Konvention, Kommentar und
Disziplin. Die Tabelle „Vorher im Kommentar, jetzt im Code“ aus der
Teilnehmerfassung ist die Kurzfassung dieses Bausteins und eignet sich als
letzte Folie, erweitert um je eine Zeile aus 01 bis 09.

## Für die Nachbereitung

- Konzeptheft: Kapitel „C++17 im Einzelnen“.
- Für die Kursnachbereitung: Zeiten der Blöcke 01 bis 10 notieren, wie im
  Vorschlag für den Piloten vorgesehen.
