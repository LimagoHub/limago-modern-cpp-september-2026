# 09-concurrency-overview

## Worum es geht

Bis C++98 kannte der Standard keine Threads. Wer nebenläufig programmiert
hat, hat es gegen eine Betriebssystem-API getan: pthread, Win32 oder die
Task- und Mutex-Funktionen eines RTOS. Deren Schnittstelle ist C:
Funktionszeiger mit `void*`, Handles als `int`, Sperren mit `lock` und
`unlock` von Hand. Welche Sperre welche Daten schützt, steht im Kommentar.
Wer einen Thread einsammeln muss, steht nirgends.

Seit C++11 gibt es `std::thread`, `std::mutex`, `std::lock_guard`,
`std::condition_variable`, `std::atomic` und ein Speichermodell, das
festlegt, was ein Thread vom anderen sieht. Dieser Baustein ist bewusst ein
Überblick. Er zeigt drei Dinge:

1. **Eine Sperre ist eine Ressource.** `lock_guard` ist RAII wie in
   Baustein 01, nur für einen Mutex statt einer Datei.
2. **Ein data race ist undefined behavior**, nicht Timing-Pech. Und
   `volatile` hilft nicht.
3. **Ein Thread ist eine Ressource.** Wer ihn startet, besitzt ihn und muss
   ihn einsammeln.

Speichermodell, Atomics im Einzelnen und lock-freie Verfahren gehören in
einen eigenen Kurs.

## Die Denkumstellung

Die alte Frage lautet: *Wo muss ich `lock` und `unlock` hinschreiben?*

Die neue Frage lautet: *Wem gehören diese Daten, und wer darf sie wann
anfassen?* Drei Antworten, in dieser Reihenfolge:

- **Nicht teilen.** Daten, die nur ein Thread sieht, brauchen keine Sperre.
  Jeder Thread rechnet für sich und gibt das Ergebnis einmal ab.
- **Wenn teilen, dann mit Sperre im selben Objekt.** Mutex und Daten sind
  Member derselben Klasse, und nur deren Methoden sperren. Das ist Baustein
  04 (Invarianten) für Nebenläufigkeit.
- **Wer startet, besitzt.** Ein Thread gehört einem Objekt, dessen
  Destruktor ihn einsammelt.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt. Die `before`-Fassungen
von a bis c benutzen eine simulierte Betriebssystem-API
([`os_api.hpp`](a-lock-guard/before/os_api.hpp)) im C-Stil, wie man sie aus
pthread oder einem RTOS kennt. Die Simulation ist intern mit C++11
geschrieben, damit sie mit MinGW und MSVC gleich baut.

Die Beispiele d bis f kommen aus einem Java-Kurs und sind 1:1 übertragen.
Sie zeigen, wo sich Java und C++ bei Threads unterscheiden: Wer einsammelt,
was `volatile` bedeutet, was `synchronized` ersetzt.

### a-lock-guard: Die Sperre, die nicht freigegeben wird

Pfad: [`a-lock-guard/before`](a-lock-guard/before/main.cpp), [`a-lock-guard/after`](a-lock-guard/after/main.cpp)

Ein Ereignisprotokoll, das der Hauptthread und ein Sensor-Thread
beschreiben. `log_value` sperrt von Hand und hat einen Fehlerpfad, der vor
dem `unlock` zurückkehrt:

```text
main:   Wert 5 protokolliert
main:   Wert -1 abgelehnt
sensor: Wert 7 verloren: Sperre nach 100 ms nicht frei
Eintraege: 1 (erwartet 2)
```

Die simulierte Sperre hat einen Zeitablauf wie ein RTOS-Mutex. Ohne ihn
würde der Sensor-Thread für immer warten.

In `after` sind Protokoll und Mutex eine Klasse, und `add` sperrt mit
`std::lock_guard` (C++11). Der Destruktor gibt frei, auch auf dem
Fehlerpfad. Für mehrere Mutexe auf einmal gibt es `std::scoped_lock`
(C++17), das sie ohne Deadlock in einer festen Reihenfolge sperrt.

**Frage an dich:** Wie viele `unlock` stehen in eurem Code, und wie viele
`return` zwischen `lock` und `unlock`?

### b-data-race: volatile zählt nicht mit

Pfad: [`b-data-race/before`](b-data-race/before/main.cpp), [`b-data-race/after`](b-data-race/after/main.cpp)

Zwei Erfassungs-Threads erhöhen je eine Million Mal einen gemeinsamen
`volatile`-Zähler:

```text
Messwerte: 1059299 (erwartet 2000000)
```

Die Zahl ändert sich bei jedem Lauf, im Debug- wie im Release-Build.
`volatile` sorgt dafür, dass jeder Zugriff wirklich stattfindet. Es macht
aus `++` aber keinen unteilbaren Vorgang: Lesen, Addieren, Schreiben sind
drei Schritte, und der andere Thread kann dazwischen kommen. Seit C++11 ist
das ein data race und damit undefined behavior (Baustein 08).

In `after` zählt jeder Thread in einer eigenen Variablen und meldet das
Ergebnis einmal, unter einer Sperre. Das ist schneller als jede
Synchronisation pro Messwert. `std::atomic<unsigned long>` (C++11) mit
`++` wäre auch korrekt, kostet aber zwei Millionen gesperrte Befehle.

**Frage an dich:** Wofür ist `volatile` dann da?

### c-thread-owner: Der Thread, den niemand einsammelt

Pfad: [`c-thread-owner/before`](c-thread-owner/before/main.cpp), [`c-thread-owner/after`](c-thread-owner/after/main.cpp)

`run_capture` startet einen Erfassungs-Thread und sammelt ihn mit
`os_thread_join` ein. Der Fehlerpfad „Sensor nicht bereit“ kehrt vorher
zurück:

```text
Lauf 1: 0, 20 Messwerte
Lauf 2: -2 (Sensor nicht bereit)
Offene Thread-Handles: 1 (erwartet 0)
```

Bei pthread ist das ein Leck wie ein nicht geschlossenes Dateihandle. Hätte
`run_capture` die Daten auf dem Stack angelegt, liefe der Thread jetzt auf
totem Speicher weiter.

In `after` gehört der Thread einem `JoiningThread`, dessen Destruktor
`join` aufruft. Die Klasse ist acht Zeilen lang und nur verschiebbar, nicht
kopierbar. C++20 bringt sie als `std::jthread` mit, dazu eine Möglichkeit,
den Thread zum Aufhören aufzufordern.

**Frage an dich:** Warum nicht einfach `std::thread`? Was passiert, wenn
ein `std::thread` zerstört wird, der noch nicht eingesammelt ist?

### d-thread-join: Java wartet, C++ nicht

Pfad: [`d-thread-join/before`](d-thread-join/before/main.cpp), [`d-thread-join/after`](d-thread-join/after/main.cpp)

Drei Threads fragen je einen Port ab. `main` wartet auf den zweiten,
startet den dritten und endet. In Java ist das in Ordnung, weil die JVM
auf alle gestarteten Threads wartet. In C++ werden am Ende von `main` die
`std::thread`-Objekte zerstört, zwei davon laufen noch:

```text
terminate called without an active exception
```

Mit MSVC im Debug-Build kommt stattdessen der Dialog „abort() has been
called“. In `after` werden alle drei eingesammelt.

### e-visibility: Java-volatile ist C++-atomic

Pfad: [`e-visibility/before`](e-visibility/before/main.cpp), [`e-visibility/after`](e-visibility/after/main.cpp)

Ein Hintergrund-Thread lädt einen Akku um eine Stufe, `main` wartet aktiv
darauf. Im Java-Original steht `volatile` am Feld. In `before` steht ein
einfaches `int`, also ein data race. Mit GCC 13.3 unter Linux:

```text
-O0: Battery{name='Pufferakku', level=11}     laeuft durch
-O1:                                          haengt in der Schleife
-O2: Battery{name='Pufferakku', level=10}     Schleife gestrichen
```

Bei `-O2` ist die Warteschleife nicht mehr im Programm. Der Compiler darf
annehmen, dass kein anderer Thread `level_` ändert, dann ist die Schleife
eine Endlosschleife ohne Wirkung, und die darf er nach dem Standard
streichen.

In `after` ist `level_` ein `std::atomic<int>` (C++11). Das entspricht dem
Java-`volatile`, nicht das C++-`volatile`. Außerdem gehört der Lade-Thread
dem Akku, statt mit `detach` verloren zu gehen.

### f-bank-lock: synchronized heißt lock_guard

Pfad: [`f-bank-lock/before`](f-bank-lock/before/main.cpp), [`f-bank-lock/after`](f-bank-lock/after/main.cpp)

Drei Überweisungen zwischen drei Konten laufen gleichzeitig. Jede schreibt
den Kontostand auf einen Zettel, braucht eine Weile und schreibt dann
zurück. Ohne Sperre geht Geld verloren:

```text
Summe: 160 Euro (erwartet 180)
```

Im Java-Original steht `synchronized (konten)` um den Block. In `after` ist
das ein `std::mutex` als Member der Bank und ein `std::lock_guard` in
`transfer`. Die drei Überweisungen laufen dann nacheinander, die Summe
stimmt. Das Java-Original lässt `Angestellter` von `Thread` erben; in C++
bekommt `std::thread` einfach ein Lambda.

**Frage an dich:** Eine Sperre für die ganze Bank serialisiert alles. Wie
sähe es mit einer Sperre pro Konto aus, und was passiert, wenn zwei
Überweisungen in entgegengesetzter Richtung gleichzeitig laufen?

## Übung

Pfad: [`exercises/09-concurrency-overview`](../../exercises/09-concurrency-overview/). Aufgabenstellung in
[`task.md`](../../exercises/09-concurrency-overview/task.md), Startpunkt in
[`start/`](../../exercises/09-concurrency-overview/start/main.cpp).

Eine Messwerterfassung mit zwei Kanälen, geschrieben gegen die simulierte
Betriebssystem-API. Sie zählt falsch, verliert Ereignisse und lässt einen
Thread liegen. Du stellst sie auf `std::thread`, `std::mutex` und
`lock_guard` um.

## Stolpersteine

**`volatile` ist keine Synchronisation.** In C und C++ heißt `volatile`:
Jeder Zugriff findet statt, so wie er dasteht. Das braucht man für
Hardware-Register und für Variablen, die ein Signal-Handler ändert
(`volatile std::sig_atomic_t`). Es macht keinen Zugriff unteilbar und
ordnet nichts zwischen Threads. In Java und C# bedeutet `volatile` etwas
anderes, dort entspricht es eher `std::atomic`.

**Ein `std::thread`, der noch läuft, darf nicht zerstört werden.** Der
Destruktor ruft dann `std::terminate`. Vor dem Ende seiner Lebensdauer
muss er `join` oder `detach` gesehen haben. `detach` ist fast nie richtig:
Der Thread läuft weiter, und niemand weiß, wann er fertig ist und ob die
Daten, auf die er zugreift, noch leben.

**`lock_guard` braucht einen Namen.** `std::lock_guard<std::mutex>{m_};`
ohne Variablennamen erzeugt ein temporäres Objekt, das am Ende der Zeile
wieder freigibt. Der Rest des Blocks ist ungeschützt. GCC und MSVC warnen
hier nicht zuverlässig.

**Ein Mutex ist nicht rekursiv.** Wer in einer gesperrten Methode eine
andere Methode aufruft, die denselben Mutex sperrt, hat undefined behavior,
meist einen Deadlock. Abhilfe ist eine private Methode, die voraussetzt,
dass die Sperre schon gehalten wird (`print_balances_locked` in f).
`std::recursive_mutex` gibt es, verdeckt aber meist ein Designproblem.

**Ohne Exceptions.** Der Konstruktor von `std::thread` und `lock()` von
`std::mutex` melden Fehler mit `std::system_error`. Mit `-fno-exceptions`
bricht das Programm in diesem Fall ab. Für die meisten Projekte ist das
akzeptabel, weil ein Thread, der nicht startet, ohnehin ein fataler Fehler
ist. Wer es anders braucht, bleibt bei der Betriebssystem-API und kapselt
sie in eine eigene RAII-Klasse.

**Werkzeuge.** ThreadSanitizer (`-fsanitize=thread`) findet data races
zuverlässig, aber nur mit GCC oder Clang unter Linux und macOS. MinGW und
MSVC haben ihn nicht. Auf den Kursrechnern bleibt der Blick in den Code.

## Diskussionspunkte

**„Wir haben ein RTOS, `std::thread` gibt es bei uns nicht.“** Das ist
oft richtig. Ohne Betriebssystem oder mit einem RTOS ohne passende
Anbindung fehlt `<thread>`. Die Denkweise gilt trotzdem: Eine eigene
RAII-Klasse um den RTOS-Mutex (`lock` im Konstruktor, `unlock` im
Destruktor) ist zehn Zeilen lang und beseitigt Beispiel a. `std::atomic`
funktioniert in der Regel auch ohne Betriebssystem, solange der Typ
lock-free ist (`std::atomic<T>::is_always_lock_free`, C++17). Ob der
Compiler dafür eine Hilfsbibliothek (`libatomic`) braucht, hängt vom Ziel
ab.

**„Bei uns läuft das seit Jahren.“** Beispiel b zeigt, dass ein data race
nicht jedes Mal auffällt. Beispiel e zeigt, dass es je nach
Optimierungsstufe etwas anderes tut. Beides ist dasselbe Argument wie in
Baustein 08.

**Die Abschlussfrage für den Baustein:** Welche Daten in eurem Code werden
von mehr als einem Thread oder Interrupt angefasst, und wo steht, welche
Sperre sie schützt?
