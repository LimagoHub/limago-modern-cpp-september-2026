# A10 std::optional als Platz für ein Objekt (Anhang)

## Worum es geht

In 10-cpp17-delta (`a-optional`) ist `std::optional<T>` ein Rückgabetyp:
„vielleicht ein Wert“ statt `bool` plus Ausgabeparameter oder `-1`. Dieser
Anhang zeigt die zweite Rolle: `std::optional<T>` (C++17, `<optional>`) als
Member, der ein Objekt mal enthält und mal nicht. Eine Funkverbindung hält
einen seriellen Port nur, solange sie verbunden ist. Wer keine dynamische
Allokation hat, kann dafür kein `new` nehmen und baut sich Speicher im
Objekt, placement new und ein Flag. Genau das ist `std::optional`.

## Die Denkumstellung

- Mit Speicher, Flag und placement new ist die lifetime des Ports
  Disziplin: Jede Stelle, die konstruiert, muss vorher prüfen, ob schon
  einer lebt, und ihn zerstören. Jede Stelle, die zugreift, muss das Flag
  prüfen. Das steht im Kommentar.
- `std::optional<SerialPort>` hält dieselben Bytes und dasselbe Flag, aber
  die Regeln stehen im Typ: `emplace()` zerstört einen vorhandenen Wert,
  bevor es den neuen konstruiert. `reset()` zerstört ihn. Der Destruktor
  von `optional` zerstört ihn, falls vorhanden. `RadioLink` braucht keinen
  eigenen Destruktor mehr (Rule of Zero, Baustein 01/02).
- Kein Heap: `optional` liegt im Objekt. Das passt zu Umgebungen ohne
  dynamische Allokation.

## Beispiele

Pfad: [`before`](before/main.cpp), [`after`](after/main.cpp)

`before`: `RadioLink` mit `alignas(SerialPort) unsigned char storage_[...]`,
`bool connected_`, placement new in `connect()` und explizitem
Destruktoraufruf in `disconnect()`. Der Fehler: `connect()` prüft nicht, ob
schon ein Port lebt. Beim Wechsel der Baudrate wird COM3 zweimal geöffnet
und nur einmal geschlossen:

```text
verbinden:
  COM3 geoeffnet (115200 Baud)
  COM3 <- PING
Baudrate wechseln:
  COM3 geoeffnet (9600 Baud)
  COM3 <- PING
Ende:
  COM3 geschlossen
```

Der Compiler warnt nicht, weder GCC noch MSVC.

`after`: `std::optional<SerialPort> port_`. `connect()` ist ein Einzeiler
mit `emplace()`, `disconnect()` einer mit `reset()`:

```text
Baudrate wechseln:
  COM3 geschlossen
  COM3 geoeffnet (9600 Baud)
...
trennen:
  COM3 geschlossen
  send: nicht verbunden
wieder verbinden:
  COM4 geoeffnet (115200 Baud)
sizeof(SerialPort) = 4, sizeof(std::optional<SerialPort>) = 8
Ende:
  COM4 geschlossen
```

Ausgabe identisch mit GCC (MinGW) und MSVC 19.41.

## Was man wissen muss

- `emplace(args...)` konstruiert in place. `SerialPort` ist weder kopierbar
  noch verschiebbar (die gelöschte Kopie unterdrückt auch den impliziten
  move), und trotzdem geht es. Mit `port_ = SerialPort(3, 9600)` ginge es
  nicht, die Zuweisung braucht einen move- oder Kopierkonstruktor.
- `emplace()` zerstört den alten Wert, bevor der neue entsteht. Es gibt
  also einen Moment ohne Port. Wirft der Konstruktor des neuen, ist das
  `optional` danach leer. Wer den alten behalten will, bis der neue sicher
  steht, braucht zwei Objekte.
- `*opt` und `opt->` prüfen nicht. Zugriff auf ein leeres `optional` ist
  undefined behavior, wie bei einem Nullzeiger. `opt.value()` prüft und
  wirft `std::bad_optional_access`. Ohne Exceptions: erst `if (opt)` oder
  `has_value()`, dann `*opt`.
- `sizeof(std::optional<T>)` ist `sizeof(T)` plus ein Flag, aufgerundet auf
  die Ausrichtung von `T`. Hier 4 + 1 → 8. Das sagt der Standard nicht
  wörtlich, es ist das, was GCC und MSVC tun. Verbindlich ist nur: kein
  Heap.
- Ein Objekt, das per move aus einem `optional` geholt wird
  (`auto p = std::move(*opt);`), lässt das `optional` gefüllt zurück, mit
  einem moved-from Wert. Leer wird es nur durch `reset()`.
- `std::optional<T&>` gibt es in C++17 nicht. Für „vielleicht eine Referenz“
  bleibt ein Zeiger (`T*`, Baustein 07).
- `std::optional<bool>` ist erlaubt, aber `if (opt)` fragt, ob ein Wert da
  ist, nicht, ob er `true` ist. Lesbarer ist meist ein eigenes `enum`.
- Das `before` ist kein konstruiertes Problem: placement new über ein
  lebendes Objekt beendet dessen lifetime, ohne den Destruktor aufzurufen.
  Das ist erlaubt. Hängt das Programm an dem, was der Destruktor tut (hier:
  Port schließen), ist es nach C++17 [basic.life]/5 undefined behavior. In
  der Praxis: ein Handle, das offen bleibt.
- Vor C++17: `boost::optional` hat dieselbe Schnittstelle. Ohne Boost
  bleibt die Handarbeit aus `before`, am besten in einer eigenen kleinen
  Klasse gekapselt, damit die Regeln nur an einer Stelle stehen.

## Diskussion

Wo habt ihr Speicher plus Flag plus placement new, oder ein
`init()`/`deinit()`-Paar, das nur deshalb existiert, weil ein Member nicht
im Konstruktor entstehen kann? Und wer stellt dort sicher, dass `init()`
nicht zweimal läuft?
