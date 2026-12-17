# 09-concurrency-overview — Trainerfassung

*Antworten auf die Seminarfragen, Lösung der Übung und Hinweise zur
Durchführung. Die Teilnehmerfassung ist
[`examples/09-concurrency-overview/README.md`](../examples/09-concurrency-overview/README.md)
und [`exercises/09-concurrency-overview/task.md`](../exercises/09-concurrency-overview/task.md).*

*Geprüft: alle Beispiele und die Übung mit GCC 13.3 unter Linux, jeweils
`-O0` und `-O2`, mit den angegebenen Ausgaben; `after` und `solution`
warnungsfrei mit `-Wall -Wextra -Wpedantic` und ohne Befund mit
`-fsanitize=thread`. Die Übungslösung zusätzlich mit
`-fsanitize=address,undefined`. Nicht geprüft: die Beispiele mit MinGW-GCC
13.1 und MSVC. Die `before`-Fassungen übersetzen nicht mit `-std=c++98`,
weil die simulierte API C++11 braucht. Der Code darunter ist C++98-Stil.*

## Einordnung und Zeit

Baustein 09 ist der erste Block an Tag 5, vor dem C++17-Delta. Laut
Kundenvorschlag ist er bewusst knapp: Thread und Sperren als Ersatz für
die Eigenbauten, `lock_guard` als RAII, data race ist undefined behavior,
`volatile` hilft nicht. `async` und `condition_variable` stehen im Anhang
(A3, A4) und werden hier nur erwähnt. Geschätzt, nicht gemessen:

| Teil | Minuten |
|---|---|
| a-lock-guard | 15 |
| b-data-race | 15 |
| c-thread-owner | 15 |
| d bis f, zusammen | 25 |
| Übung 09 mit Nachbesprechung | 40 |
| Diskussion | 10 |

Gut zwei Stunden. Die Beispiele d bis f sind die Reserve: Wenn es
eng wird, nur e zeigen. Es ist das stärkste der drei, weil es gleichzeitig
08 wiederholt.

**Vorbereitung:** e-visibility vorher mit `mingw-release` bauen und
laufen lassen. Die Ausgaben oben stammen von GCC 13.3 unter Linux. Ob
MinGW-GCC 13.1 die Schleife bei `-O2` ebenfalls streicht, ist nicht
geprüft. Es ist derselbe Optimierer, ich erwarte es, aber vor Publikum
sollte man es wissen. d-thread-join vorher mit MSVC laufen lassen, falls
man den Abort-Dialog zeigen will.

## Beispiel a-lock-guard

**Frage: Wie viele `unlock` stehen in eurem Code, und wie viele `return`
zwischen `lock` und `unlock`?**

Keine Antwort im Plenum erzwingen. Der Punkt ist: Jedes `return`, jedes
`break`, jeder Fehlerpfad, der später dazukommt, muss an das `unlock`
denken. Das ist dieselbe Lage wie `fclose` in Baustein 01, und die
Antwort ist dieselbe: Die Freigabe gehört in einen Destruktor.

Was zu besprechen ist:

- `lock_guard` ist C++11 und kann nur sperren und freigeben.
  `unique_lock` (C++11) kann zusätzlich vorzeitig freigeben, mit
  Zeitablauf sperren (`try_lock_for` an einem `timed_mutex`) und wird von
  `condition_variable` gebraucht (A4). `scoped_lock` (C++17) sperrt
  mehrere Mutexe deadlockfrei; mit C++11 nimmt man `std::lock` und
  `lock_guard` mit `std::adopt_lock`.
- Der Mutex ist `mutable`, damit `size() const` sperren kann. Das ist der
  übliche Fall für `mutable`: Die Sperre gehört nicht zum logischen Zustand.
- Wer ein RTOS ohne `std::mutex` hat: eigene RAII-Klasse um den
  RTOS-Mutex, gleiches Muster. Das gehört in die Diskussion am Ende.

## Beispiel b-data-race

**Frage: Wofür ist `volatile` dann da?**

Antwort: Für Speicher, den etwas anderes als das Programm ändert oder
liest: Hardware-Register (memory-mapped I/O) und Variablen, die ein
Signal-Handler schreibt (`volatile std::sig_atomic_t`). `volatile`
verhindert, dass der Compiler Zugriffe weglässt, zusammenfasst oder
umordnet, und zwar nur gegenüber anderen `volatile`-Zugriffen. Es sagt
nichts über die Reihenfolge, in der ein anderer Kern die Schreibzugriffe
sieht, und es macht `++` nicht unteilbar.

Was zu besprechen ist:

- Die Zahl schwankt von Lauf zu Lauf, bei mir zwischen gut einer Million
  und 1,4 Millionen. Auf einem Rechner mit einem Kern kann sie sogar
  stimmen. Ein Test, der durchläuft, beweist nichts (wie in 08).
- `std::atomic` nur nennen, nicht vertiefen. Speichermodell, Memory Order
  und lock-freie Verfahren sind laut Vorschlag ein eigener Kurs.
- Zum Vergleich gemessen (GCC 13.3, Linux, 4 Kerne, `-O2`): zwei Threads,
  je eine Million `++` auf einem gemeinsamen `std::atomic<unsigned long>`
  brauchen gut 30 ms, zwei lokale Zähler unter 1 ms. Der Grund ist, dass
  beide Kerne um dieselbe Cache-Zeile kämpfen. Das ist das stärkste
  Argument für „nicht teilen“.
- ThreadSanitizer findet das Race in `before` sofort, geprüft unter Linux.
  Auf den Kursrechnern gibt es ihn nicht.

## Beispiel c-thread-owner

**Frage: Warum nicht einfach `std::thread`? Was passiert, wenn ein
`std::thread` zerstört wird, der noch nicht eingesammelt ist?**

Antwort: Der Destruktor ruft `std::terminate`. Das ist eine bewusste
Entscheidung von C++11: Ein automatisches `join` kann hängen, wenn der
Thread nicht endet, ein automatisches `detach` lässt den Thread auf Daten
weiterlaufen, die gleich sterben. Also keins von beiden, sondern ein lauter
Abbruch. C++20 hat sich mit `std::jthread` für `join` entschieden und
dazu `std::stop_token` eingeführt, damit man den Thread vorher bitten kann,
aufzuhören.

Was zu besprechen ist:

- `JoiningThread` ist nur verschiebbar. Der Move-Konstruktor ist
  `= default`, damit sind Kopieren und Kopierzuweisung gelöscht. Die
  Move-Zuweisung ist nicht deklariert und wird nicht erzeugt, weil es
  einen eigenen Destruktor gibt. Das ist Absicht: Eine Move-Zuweisung
  müsste erst den alten Thread einsammeln. Verbindung zur Frage aus
  Übung 01 (keine Move-Operationen löschen).
- Der Konstruktor nimmt einen fertigen `std::thread` per Wert und schiebt
  ihn mit `std::move` in das Member (sink-Parameter, 03). Am Aufruf steht
  `JoiningThread w{std::thread{[&] { ... }}};`: Die Übergabe der ownership
  ist sichtbar, wie bei einem `unique_ptr`, der einen rohen Zeiger
  übernimmt. Bewusst kein Template-Konstruktor mit `std::forward`: Der
  bräuchte forwarding references, und ein `explicit` Template, das alles
  nimmt, fängt auch Kopierversuche ab und liefert dann lange
  Fehlermeldungen.
- Im Fehlerpfad von `after` wartet `run_capture`, bis der Thread fertig
  ist. Das ist richtig, kann aber dauern. Ohne `stop_token` braucht man
  dafür ein eigenes Stop-Flag, und das muss ein `std::atomic<bool>` sein,
  kein `volatile bool`.

## Beispiele d bis f

d und e sind bewusst Tierbeispiele, zur Auflockerung und wegen der Pointe
(das gefütterte Schwein, das bei `-O2` nicht zunimmt). Sonst verwenden die
Unterlagen keine Tierbeispiele; diese beiden sind die abgesprochene
Ausnahme.

**d-thread-join.** Ein C++-Programm wartet am Ende von `main` auf keinen
Thread. Mit GCC kommt „terminate called without an active exception“, mit MSVC im Debug-Build der Dialog „abort() has been
called“. Ausgaben vor dem Abbruch können fehlen, wenn `stdout` gepuffert
ist (in der CLion-Konsole nicht der Fall, umgeleitet in eine Datei schon).

**e-visibility.** Die drei Ausgaben (`-O0` läuft,
`-O1` hängt, `-O2` streicht die Schleife) sind mit GCC 13.3 geprüft. Bei
`-O2` stehen im Code von `main` drei Aufrufe von `print` hintereinander,
ohne Schleife dazwischen. Das im Compiler Explorer zu zeigen, lohnt sich.

`after-cv` nur zeigen, wenn die Frage nach dem aktiven Warten kommt, oder
als Brücke zu A4. Messung mit GCC 13.3: 1,8 s Wartezeit, praktisch null
CPU-Zeit; `after` lastet in derselben Zeit einen Kern voll aus (im
Task-Manager sichtbar). ThreadSanitizer meldet bei `after-cv` nichts.
`mutable` an Mutex und condition_variable ist der legitime Fall aus 04:
`gewicht()` und `warte_auf_gewicht()` sind `const`, müssen aber sperren.

Warum darf der Compiler die Schleife streichen? Zwei Regeln greifen
zusammen: Ohne Synchronisation darf er annehmen, dass `gewicht_` sich in der
Schleife nicht ändert (sonst wäre es ein data race). Und eine Schleife ohne
Ein- und Ausgabe, ohne `volatile`- und ohne atomare Zugriffe darf er als
endend annehmen (Fortschrittsgarantie, [intro.progress], seit C++11).
Eine endlose Schleife, die als endend gilt, kann weg.

Mit `volatile int` statt `int` läuft `before` in allen Stufen durch. Das
ist die Falle: Es sieht richtig aus, ist aber weiterhin ein data race, und
`gewicht_ = gewicht_ + 1` aus zwei Threads verlöre Kilos wie in b.

**f-bank-lock.** Die erwartete Ausgabe von `before` ist immer 160: Die
Überweisung 2 nach 0 schreibt nach 100 ms auf Konto 1, die Überweisung 0
nach 1 schreibt nach 300 ms ihren alten Zettel darüber. In `after` laufen
die drei nacheinander, gut 600 ms.

**Frage: Eine Sperre pro Konto, und zwei Überweisungen in
entgegengesetzter Richtung?** Antwort: Jede sperrt zuerst ihr Quellkonto
und wartet dann auf das Zielkonto, das der andere hält: Deadlock. Abhilfe:
beide Sperren auf einmal mit `std::scoped_lock lock{a.m, b.m};` (C++17)
oder `std::lock` (C++11). Die sperren in einer Reihenfolge, die keinen
Deadlock erzeugt. Alternative ohne Bibliothek: immer zuerst das Konto mit
der kleineren Nummer.

## Übung 09

Lösung: [`exercises/09-concurrency-overview/solution/main.cpp`](../exercises/09-concurrency-overview/solution/main.cpp).

Die drei Ursachen:

- **Messwerte zu wenig:** `++g_total` aus zwei Threads auf einem
  `volatile`-Zähler, data race (b).
- **Ereignisse verloren:** Der Selbsttest mit Code `-1` kehrt in
  `log_event` vor `os_mutex_unlock` zurück. Danach läuft jeder Versuch
  in den Zeitablauf (a).
- **Offenes Handle:** `run_acquisition` kehrt bei Kanal 2 vor
  `os_thread_join(t1)` zurück (c).

Zu den Schritten:

- Schritt 3: Die beste Lösung teilt nichts. Jeder Kanal zählt in seinem
  `Channel`-Objekt, `main` addiert nach dem Einsammeln. Danach braucht es
  keine Sperre, weil `join` dafür sorgt, dass `main` alles sieht, was der
  Thread geschrieben hat. Wer `std::atomic` nimmt, liegt nicht falsch,
  siehe Zusatz.
- Schritt 4: Ein bloßes `std::thread` in `run_acquisition` führt auf dem
  Fehlerpfad zu `std::terminate`. Das ist besser als das stille Leck, aber
  keine Lösung. Wer das selbst entdeckt, hat den Baustein verstanden.
- Achtung beim Umbau: Wer `os_mutex_destroy` ans Ende von `main` setzt,
  solange in `start` noch ein Thread liegen bleibt, zerstört die Sperre,
  während der Thread sie benutzt. Das Programm hängt dann beim Beenden.
  `start` ruft deshalb absichtlich kein `os_mutex_destroy` auf.

Zu den Zusatzfragen:

- `std::atomic<unsigned long>` liefert 2000000. Die Laufzeit siehe oben
  (b): Faktor 30 und mehr gegen getrennte Zähler, gemessen mit GCC 13.3
  unter Linux. Auf den Kursrechnern nicht gemessen.
- Eine Methode, die denselben `std::mutex` noch einmal sperrt: undefined
  behavior, in der Praxis ein Deadlock (GCC) oder eine Ausnahme bzw. ein
  Abbruch (MSVC erkennt es im Debug-Build nach meinem Kenntnisstand, nicht
  geprüft).

## Diskussion

**„Wir haben ein RTOS.“** Nicht dagegen argumentieren. Die Frage ist, ob
der Mutex des RTOS in einer RAII-Klasse steckt oder nicht. Wenn nicht,
haben sie Beispiel a im Code. Für Host-Tests (Simulation auf dem PC) ist
`std::thread` trotzdem nützlich.

**„volatile hat bei uns immer gereicht.“** Auf einem Kern, ohne
Optimierer, der quer über Funktionen schaut, mit Zugriffen, die der
Prozessor ohnehin unteilbar ausführt: vielleicht. Beispiel e zeigt, dass
das an der Optimierungsstufe hängt. Für Interrupt-Handler auf einem
Single-Core-Controller ist `volatile` plus Interrupts sperren die übliche
Praxis; das ist nicht Thema dieses Bausteins, aber ehrlich zu sagen.

**Brücke zum C++17-Delta:** `std::scoped_lock`, `std::shared_mutex`
(Lese-Schreib-Sperre, C++17) und `is_always_lock_free` sind die
C++17-Teile dieses Themas.

## Für die Nachbereitung

- Konzeptheft: Kapitel „Nebenläufigkeit im Überblick“, dazu der Einwand
  „volatile reicht doch“.
- Anhang A3 (`async`, `future`) und A4 (`condition_variable`) für alle,
  die weiter wollen.
