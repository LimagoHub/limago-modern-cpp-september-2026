---
title: "Deleter bei Move, Kopie und Umwandlung"
subtitle: "Trainerfassung (Baustein 03, Bezug zu 01)"
lang: de
documentclass: article
papersize: a4
fontsize: 11pt
geometry: "left=2.5cm,right=2.5cm,top=2.5cm,bottom=2.5cm"
toc: true
toc-depth: 2
numbersections: true
colorlinks: true
linkcolor: black
mainfont: "DejaVu Serif"
sansfont: "DejaVu Sans"
monofont: "DejaVu Sans Mono"
---

# Zu dieser Fassung

Diese Fassung ist vollständig: Fragen mit Antworten, Übungen mit Lösungen,
Stolpersteine mit Vorführhinweisen. Für die Teilnehmer wird sie
zurückgebaut. Was dabei wegfällt, ist einheitlich markiert:

- Absätze, die mit **Antwort:**, **Lösung:** oder **Vorführen:** beginnen,
- Abschnitte mit „(Trainer)“ in der Überschrift,
- Kapitel 7 „Zurückbauen“.

Der Hintergrund steht im Konzeptheft, Kapitel „Deleter bei Move, Kopie und
Umwandlung“. Diese Fassung setzt ihn voraus und wiederholt ihn nicht.

**Einordnung.** Das Thema gehört zu Baustein 03 (Move). In Baustein 01
reichen Deleter ohne Zustand, und die README zu 01 verweist bereits hierher.
Voraussetzung ist, dass die Gruppe `std::move` und die Move-Operationen von
`unique_ptr` kennt.

**Zeitbedarf (Schätzung, nicht erprobt).** Etwa 60 bis 75 Minuten: 15 für die
Fragen, 35 bis 45 für die Übungen A bis D, 10 bis 15 für Stolpersteine und
Diskussion.

**Code.** Übung A ist als Teilprojekt
[`examples/03-move/c-pool-deleter`](../examples/03-move/c-pool-deleter/demo/main.cpp)
im Repo. Die übrigen Code-Stücke liegen als einzelne Dateien unter
[`trainer/03-deleter-code/`](03-deleter-code/) und werden direkt übersetzt,
zum Beispiel `g++ -std=c++17 -Wall -Wextra uebung-c-fehler.cpp`. Alles ist
mit GCC 13.3 (Linux) unter `-std=c++17 -Wall -Wextra -Wpedantic` gebaut und
ausgeführt. Unter MinGW-w64 GCC 13.1 und MSVC ist nichts davon geprüft.

# Das gemeinsame Beispiel: ein Pufferpool ohne Heap

Ein Pool mit einer festen Zahl von Puffern in einem Array, wie er in
hardwarenahen Projekten vorkommt. Es gibt mehrere Pools, etwa einen je
Schnittstelle. Ein Puffer muss in den Pool zurück, aus dem er kam.

```cpp
struct Buffer { std::array<unsigned char, 256> data; };

class BufferPool {               // vollstaendig in pool.hpp
public:
    explicit BufferPool(const char* name);
    auto take() -> Buffer*;              // nullptr, wenn alle belegt
    auto give_back(Buffer* b) -> void;   // meldet fremde Puffer
    auto in_use() const -> int;
};

struct PoolDeleter {
    BufferPool* pool = nullptr;
    auto operator()(Buffer* b) const -> void { pool->give_back(b); }
};
using PoolBuffer = std::unique_ptr<Buffer, PoolDeleter>;

inline auto acquire(BufferPool& pool) -> PoolBuffer {
    return PoolBuffer{pool.take(), PoolDeleter{&pool}};
}
```

`give_back` prüft, ob der Puffer zum Pool gehört, und gibt sonst
„FEHLER, fremder Puffer“ aus. Dafür benutzt es `std::less<const Buffer*>`,
weil der eingebaute `<` für Zeiger in verschiedene Arrays kein definiertes
Ergebnis liefert, `std::less` dagegen eine totale Ordnung garantiert. Ohne
diese Prüfung wäre ein fremder Puffer undefined behavior. Die Prüfung ist
Seminar-Hilfsmittel, damit Fehler sichtbar werden.

**Die Brücke zum Altcode.** In C sieht derselbe Pool so aus:
`pool_give(pool, buf)`. Dass `buf` zu genau diesem `pool` gehört, ist dort
Konvention: Der Aufrufer muss sich das merken. Mit `PoolDeleter` steht diese
Zuordnung im Objekt, das den Puffer besitzt. Das ist der rote Faden des
Seminars im Kleinen, und das ist auch der Grund, warum Deleter mit Zustand
überhaupt vorkommen.

**C++11-Hinweis.** `PoolDeleter{&pool}` setzt voraus, dass `PoolDeleter` ein
Aggregat ist. Mit dem Vorgabewert `= nullptr` ist er das erst seit C++14.
Unter `-std=c++11` muss der Vorgabewert entfallen. Das ist unschädlich, weil
`unique_ptr` seinen Deleter beim Standardkonstruktor wertinitialisiert,
`pool` ist dann trotzdem `nullptr`.

# Fragen fürs Seminar

## F1: Warum lässt sich `PoolBuffer` nicht kopieren?

`PoolDeleter` ist ein Zeiger in einer Struktur, also problemlos kopierbar.
Trotzdem lehnt der Compiler `PoolBuffer b = a;` ab. Warum?

**Antwort:** Copy-Konstruktor und Copy-Zuweisung von `unique_ptr` sind
gelöscht (C++11), unabhängig vom Deleter. Ob der Deleter kopierbar ist,
spielt dafür keine Rolle. Eine Kopie würde zwei Eigentümer für denselben
Puffer erzeugen, beide würden ihn zurückgeben. Der Fehler, den man
vermeiden will, ist hier ein Übersetzungsfehler.

## F2: Was steht nach einem Move in der Quelle?

```cpp
PoolBuffer a = acquire(x);
PoolBuffer b = std::move(a);
```

Was hält `a` danach? Hat `a` noch einen Deleter?

**Antwort:** `a.get()` ist `nullptr`. Einen Deleter hat `a` weiterhin, denn
der ist ein Member und wird nicht entfernt. Er wurde per Move in `b`
konstruiert. Für `PoolDeleter` ist das eine Kopie des Zeigers:
`a.get_deleter().pool` zeigt also weiter auf `x`. Der Destruktor von `a`
ruft den Deleter nicht auf, weil der Zeiger null ist. Das wird in
Stolperstein 1 wichtig.

## F3: In welchen Pool geht der alte Puffer bei einer Move-Zuweisung?

`a` hält einen Puffer aus Pool `x`, `b` einen aus Pool `y`. Dann
`b = std::move(a);`. Wohin geht der Puffer, den `b` vorher hatte?

**Antwort:** In Pool `y`, also richtig. Der Standard beschreibt die
Move-Zuweisung als `reset(u.release())`, danach
`get_deleter() = std::forward<D>(u.get_deleter())`. Der alte Puffer wird
also noch mit dem alten Deleter von `b` freigegeben, erst danach übernimmt
`b` den Deleter von `a`. Andersherum wäre es ein Fehler, und den macht die
Bibliothek nicht. In Übung A ist das Schritt 1.

## F4: Wie groß ist ein `PoolBuffer`?

Und wie groß wäre er, wenn es nur einen einzigen, globalen Pool gäbe?

**Antwort:** Mit `PoolDeleter` sind es zwei Zeiger: der Puffer und der Pool.
Mit einem Deleter ohne Zustand, der einen globalen Pool benutzt, ist es ein
Zeiger. Genau genommen garantiert der Standard die Größe nicht. libstdc++
und MSVC legen einen leeren Deleter aber so ab, dass er keinen Platz
kostet. Übung B prüft das mit `static_assert`.

## F5: Wo ist der Deleter nach der Umwandlung in `shared_ptr`?

```cpp
std::shared_ptr<Buffer> s = acquire(x);
```

Wo liegt jetzt `PoolDeleter`? Steht er noch im Typ?

**Antwort:** Er liegt im Kontrollblock von `s`. Im Typ steht er nicht mehr,
`shared_ptr<Buffer>` sieht mit `PoolDeleter` genauso aus wie mit
`default_delete`. Das nennt man type erasure. Es ist der Grund, warum man
`shared_ptr` mit verschiedenen Deletern in denselben Container stecken kann,
und es ist der Grund für F8.

## F6: Was ist an dieser Zeile in Euren Projekten problematisch?

Dieselbe Zeile wie in F5, in einem Projekt ohne dynamische Allokation.

**Antwort:** Die Umwandlung legt den Kontrollblock dynamisch an. Für den
Konstruktor aus `unique_ptr` gibt es keine Variante mit Allokator. Die Zeile
fordert also Heap an, ohne dass man es ihr ansieht. `acquire` selbst ist
allokationsfrei, ihr Ergebnis in einem `shared_ptr` nicht mehr. Wer
`shared_ptr` mit eigenem Allokator braucht, nimmt den Konstruktor
`shared_ptr(p, d, alloc)` (C++11), der aber einen Rohzeiger und einen
Deleter übernimmt, keinen `unique_ptr`.

## F7: Wie viele Deleter gibt es nach einer Kopie des `shared_ptr`?

`auto t = s;` Wie viele `PoolDeleter`-Objekte gibt es jetzt, wann läuft
der Deleter, und wo?

**Antwort:** Einen. Kopien eines `shared_ptr` kopieren den Deleter nicht,
sie teilen den Kontrollblock, und nur der Zähler ändert sich. Der Deleter
läuft genau einmal, wenn der letzte `shared_ptr` verschwindet, und zwar in
dem Thread, der diesen letzten `shared_ptr` aufgibt. Ist `give_back` nicht
threadsicher, ist das eine Frage für Baustein 09.

## F8: Zu welchem Pool gehört dieser `shared_ptr`?

Eine Funktion bekommt einen `shared_ptr<Buffer>` und will wissen, aus
welchem Pool der Puffer stammt.

**Antwort:** Mit `std::get_deleter<PoolDeleter>(s)` (C++11). Das liefert
einen Zeiger auf den Deleter im Kontrollblock, aber nur, wenn der
gespeicherte Typ exakt `PoolDeleter` ist, sonst `nullptr`. Kommt der
`shared_ptr` aus `make_shared`, aus einem anderen Deleter-Typ oder ist er
leer, liefert es `nullptr`. Übung D.

## F9: Deleter mit Zustand oder ohne? (Diskussion)

**Antwort:** Ohne Zustand, wann immer es geht. Gibt es zur Übersetzungszeit
genau einen Pool, genau ein Gerät, eine Freigabefunktion, dann gehört der
Bezug in den Deleter-*Typ*, und `unique_ptr` bleibt so groß wie ein Zeiger.
Zustand braucht der Deleter erst, wenn es zur Laufzeit mehrere Instanzen
gibt. Die Alternative ist, den Bezug in die Ressource selbst zu legen, etwa
ein Pool-Zeiger im Pufferkopf. Das kostet Platz in jedem Puffer statt in
jedem Besitzer. Welche Variante besser ist, hängt vom Projekt ab, und das
darf man so sagen.

# Übungen

## Übung A: Ausgabe vorhersagen

Ohne Compiler. Schreib auf, was das Programm ausgibt, Zeile für Zeile.
`give_back` gibt „*Pool*: Puffer *i* zurueck“ aus, oder „*Pool*: FEHLER,
fremder Puffer“.

```cpp
auto main() -> int {
    BufferPool x{"X"}, y{"Y"};
    PoolBuffer a = acquire(x);
    PoolBuffer b = acquire(y);

    std::puts("1: b = std::move(a)");
    b = std::move(a);

    std::puts("2: a.reset()");
    a.reset();

    std::puts("3: shared_ptr");
    {
        std::shared_ptr<Buffer> s = std::move(b);
        std::shared_ptr<Buffer> t = s;
        std::printf("  use_count = %ld, b leer: %d\n",
                    s.use_count(), b == nullptr);
    }

    std::puts("4: a.reset(y.take())");
    a.reset(y.take());

    std::puts("5: Ende main");
}
```

Datei: `examples/03-move/c-pool-deleter/demo/main.cpp` (identisch mit `trainer/03-deleter-code/uebung-a-vorhersage.cpp`).

**Lösung:** Tatsächliche Ausgabe (GCC 13.3):

```
1: b = std::move(a)
  Y: Puffer 0 zurueck
2: a.reset()
3: shared_ptr
  use_count = 2, b leer: 1
  X: Puffer 0 zurueck
4: a.reset(y.take())
5: Ende main
  X: FEHLER, fremder Puffer
```

**Lösung:** Erläuterung je Schritt.

1. Der alte Puffer von `b` stammt aus `y` und geht mit dem alten Deleter
   nach `y` zurück (F3). Danach hält `b` den Puffer aus `x` und einen
   Deleter auf `x`.
2. Keine Ausgabe. `a` ist nach dem Move leer, `reset()` auf einem leeren
   `unique_ptr` ruft den Deleter nicht auf.
3. Ein Kontrollblock, zwei Besitzer, ein Deleter (F5, F7). Er läuft erst am
   Ende des Blocks, wenn `t` und `s` beide weg sind, und gibt den Puffer
   nach `x` zurück. `b` ist nach der Umwandlung leer.
4. Keine Ausgabe, denn `a` war leer, es gibt nichts freizugeben. Aber: `a`
   hält jetzt einen Puffer aus `y` mit dem Deleter, der noch auf `x`
   zeigt. `reset` tauscht nur den Zeiger, nie den Deleter.
5. Am Ende von `main` wird `a` zerstört und gibt den Puffer an `x`. Das ist
   der falsche Pool. Ohne die Prüfung in `give_back` wäre das undefined
   behavior. Pool `y` behält den Puffer als belegt, ein Leck im Pool.

Erwartung: Schritt 1 und 3 werden meist richtig getippt, Schritt 4 und 5
fast nie. Genau dort liegt Stolperstein 1.

**Vorführen:** Erst tippen lassen, Zettel einsammeln oder per Handzeichen
abfragen, dann laufen lassen. Schritt 5 zuletzt aufdecken.

## Übung B: Den Deleter so klein wie möglich machen

Im System gibt es genau einen Pool, `g_pool`, als globales Objekt.

1. Schreib einen Deleter `GlobalPoolDeleter` ohne Zustand und dazu
   `using GBuffer = std::unique_ptr<Buffer, GlobalPoolDeleter>;`.
2. Prüfe mit `static_assert`, dass `GBuffer` so groß wie ein `Buffer*` ist
   und `PoolBuffer` so groß wie zwei.
3. Prüfe mit `in_use()`, dass der Puffer am Ende eines Blocks zurück im
   Pool ist.

**Lösung:**

```cpp
BufferPool g_pool{"G"};

struct GlobalPoolDeleter {
    auto operator()(Buffer* b) const -> void { g_pool.give_back(b); }
};
using GBuffer = std::unique_ptr<Buffer, GlobalPoolDeleter>;

static_assert(sizeof(GBuffer) == sizeof(Buffer*), "ohne Zustand: ein Zeiger");
static_assert(sizeof(PoolBuffer) == 2 * sizeof(Buffer*), "mit Zustand: zwei");

auto main() -> int {
    {
        GBuffer g(g_pool.take());
        std::printf("in_use G = %d\n", g_pool.in_use());
    }
    std::printf("in_use G = %d\n", g_pool.in_use());   // 1, dann 0
}
```

Datei: `uebung-b-d-groesse-und-get-deleter.cpp`. Die `static_assert`s
halten mit GCC 13.3. Wie in F4 gesagt, garantiert der Standard die Größen
nicht. Hält ein `static_assert` mit MSVC nicht, ist das ein Befund, kein
Fehler der Übung.

Bonusfrage für Schnelle: Warum steht `GlobalPoolDeleter` nicht im Header
als Lambda?

**Lösung:** Vor C++20 ist ein Lambda-Typ nicht
standardkonstruierbar. `std::unique_ptr<Buffer, decltype(l)> p(raw);`
kompiliert unter C++17 nicht, erst unter C++20 (geprüft mit GCC 13.3).

## Übung C: Was ist hier falsch?

```cpp
auto make_shared_buffer(BufferPool& pool) -> std::shared_ptr<Buffer> {
    PoolDeleter d{&pool};
    std::unique_ptr<Buffer, PoolDeleter&> u{pool.take(), d};
    return std::move(u);
}
```

1. Finde den Fehler durch Lesen.
2. Korrigiere ihn.
3. Brauchst du hier überhaupt einen `shared_ptr`?

Datei: `uebung-c-fehler.cpp`.

**Lösung:** Der Deleter-Typ ist eine Referenz, `PoolDeleter&`. Bei der
Umwandlung speichert `shared_ptr` deshalb ein
`std::reference_wrapper<PoolDeleter>` auf die lokale Variable `d`. Nach
dem `return` ist `d` zerstört. Wenn der letzte `shared_ptr` den Puffer
freigibt, ruft er einen Deleter über eine hängende Referenz auf, das ist
undefined behavior.

**Lösung:** Korrektur: Deleter als Wert.

```cpp
auto make_shared_buffer(BufferPool& pool) -> std::shared_ptr<Buffer> {
    PoolBuffer u{pool.take(), PoolDeleter{&pool}};
    return u;
}
```

Datei: `uebung-c-loesung.cpp`. `return u;` genügt, die Umwandlung erfolgt per
implizitem Move (CWG 1579, als Korrektur zu C++14). GCC warnt beim Original
mit `-Wextra` sogar vor dem `std::move` (`-Wredundant-move`). Für das
`after/`-Ziel „warnungsfrei“ muss es also weg.

**Lösung:** Zu Teil 3: Meist nein. Die Funktion hat einen Besitzer und gibt
ihn zurück, das ist `PoolBuffer`. Wer geteiltes Eigentum braucht, kann das
Ergebnis selbst umwandeln. Die Funktion sollte das nicht vorwegnehmen, schon
wegen der Allokation (F6).

**Vorführen:** Das Original zeigt den Fehler je nach Optimierung
unterschiedlich. Mit GCC 13.3 unter Linux gemessen: `-O0` stürzt mit
Segmentation fault ab, `-O2` läuft durch und gibt den Puffer scheinbar
richtig zurück. AddressSanitizer meldet `stack-use-after-return`. Das ist
eine gute Brücke zu Baustein 08: Ein grüner Release-Lauf beweist nichts.
Unter MinGW-w64 ist das nicht geprüft, und ASan steht dort laut CLAUDE.md
üblicherweise nicht zur Verfügung. Ob MSVC mit `/fsanitize=address` diesen
Fall erkennt, ist ebenfalls nicht geprüft. Nach meinem Kenntnisstand braucht
MSVC dafür eine zusätzliche Option für use-after-return.

## Übung D: Den Pool eines `shared_ptr` finden

Schreib `BufferPool* pool_of(const std::shared_ptr<Buffer>& s);`. Die
Funktion liefert den Pool, aus dem der Puffer stammt, oder `nullptr`, wenn
sie es nicht weiß. Teste mit einem `shared_ptr` aus `acquire`, einem aus
`std::make_shared<Buffer>()` und einem aus einem leeren `PoolBuffer`.

**Lösung:**

```cpp
auto pool_of(const std::shared_ptr<Buffer>& s) -> BufferPool* {
    const PoolDeleter* d = std::get_deleter<PoolDeleter>(s);
    return d ? d->pool : nullptr;
}
```

Ergebnisse mit GCC 13.3: aus `acquire` der richtige Pool, aus `make_shared`
`nullptr`, aus dem leeren `PoolBuffer` ebenfalls `nullptr`. Der
`shared_ptr` ist dann leer, ohne Kontrollblock (`use_count() == 0`), das gilt
seit LWG 2415 (C++17).

**Lösung:** Diskussion dazu: `get_deleter` braucht den *exakten* Typ. Ein
`shared_ptr` aus `unique_ptr<Buffer, PoolDeleter&>` speichert
`reference_wrapper<PoolDeleter>`, dort liefert `get_deleter<PoolDeleter>`
`nullptr` (mit GCC 13 geprüft). Type erasure heißt: Wer den Typ wiederhaben
will, muss ihn kennen.

# Stolpersteine

Jeder Stolperstein mit kurzer Erklärung, für die Trainerfassung mit Hinweis,
wie man ihn zeigt.

**1. `reset` tauscht den Zeiger, nicht den Deleter.** `p.reset(q)` gibt den
alten Zeiger mit dem vorhandenen Deleter frei und übernimmt `q`, behält aber
den Deleter. Kommt `q` aus einer anderen Quelle, passt der Deleter nicht
mehr zum Zeiger. Das gilt nicht nur nach einem Move, sondern immer. Nach
einem Move fällt es nur weniger auf, weil man den ausgeräumten Zeiger für
„neu“ hält.
**Vorführen:** Übung A, Schritt 4 und 5. Richtig wäre `a = acquire(y);`,
dann kommen Zeiger und Deleter zusammen.

**2. Referenz-Deleter überleben nicht.** `unique_ptr<T, D&>` hält nur eine
Referenz. Nach der Umwandlung in `shared_ptr` muss das Deleter-Objekt alle
`shared_ptr`- und `weak_ptr`-Kopien überleben.
**Vorführen:** Übung C, `-O0` gegen `-O2`.

**3. Move-Zuweisung durch einen Referenz-Deleter.** Ist `D` ein
Referenztyp, geht `get_deleter() = ...` durch die Referenz: Der Zustand des
Quell-Deleters wird in das Objekt geschrieben, auf das das Ziel verweist.
Damit hat der Deleter eines Dritten danach einen anderen Zustand.
Referenz-Deleter sind selten. Wenn einer auftaucht, ist die erste Frage,
ob ein Wert-Deleter nicht genügt.

**4. Versteckte Allokation.** `shared_ptr<Buffer> s = acquire(x);` fordert
einen Kontrollblock vom Heap an (F6). Das gehört in jede Code-Review-
Checkliste für Projekte ohne Heap.

**5. Nicht-Zeiger-Handles lassen sich nicht umwandeln.** Ein Deleter mit
eigenem `pointer`-Typ, etwa für einen `int`-Deskriptor, verhindert die
Umwandlung in `shared_ptr`: Der Konstruktor verlangt, dass
`unique_ptr<Y,D>::pointer` in `T*` konvertierbar ist. Die Fehlermeldung von
GCC nennt nur eine fehlende Konvertierung, nicht den Grund.

**6. `get_deleter` braucht den exakten Typ.** Übung D.

**7. Funktionszeiger als Deleter verbietet den Standardkonstruktor.**
`std::unique_ptr<FILE, int(*)(FILE*)> f;` kompiliert nicht, weil der Deleter
sonst ein Nullzeiger wäre (geprüft mit GCC 13.3). Wer den Deleter explizit
als `nullptr` mitgibt, umgeht das, und hat beim Freigeben undefined
behavior. Ein Grund mehr für Funktionsobjekte.

**8. Lambdas als Deleter vor C++20.** Ein Lambda-Typ ist vor C++20 nicht
standardkonstruierbar. Man muss das Lambda-Objekt bei jeder Konstruktion
mitgeben. Projektstandard ist C++17, deshalb benutzen die Beispiele
Funktionsobjekte.

**9. Aggregat-Initialisierung in C++11.** `PoolDeleter{&pool}` kompiliert
unter C++11 nicht, sobald ein Member einen Vorgabewert hat (siehe
Kapitel 2). Das ist für den Compiler-Zoo der Teilnehmer relevant.

**10. `return std::move(u);` ist überflüssig.** Seit CWG 1579 wird `u`
beim `return` auch in einen anderen Typ implizit verschoben, wenn dieser
einen Konstruktor mit Rvalue-Referenz anbietet. GCC warnt mit `-Wextra`
(`-Wredundant-move`). Ob sehr alte Compiler aus dem Zoo das `std::move`
noch brauchen, ist nicht geprüft. Im Zweifel ausprobieren.

**11. Der Deleter eines `shared_ptr` läuft in irgendeinem Thread.** Nämlich
in dem, der die letzte Referenz aufgibt. Ein Deleter, der eine bestimmte
Sperre oder einen bestimmten Thread braucht, verträgt sich mit `shared_ptr`
schlecht (F7).

**12. Bei Move-only-Deletern hängt die Umwandlung an der Bibliothek.** Bis
C++20 beschreibt der Standard die Umwandlung als Kopie des Deleters, LWG 3548
(C++23) korrigiert auf Move. libstdc++ von GCC 13 verschiebt auch unter
`-std=c++11`. Für ältere Toolchains und MSVC nicht geprüft.

**13. Kontrollblöcke und Fragmentierung.** `shared_ptr<T>(new T)` und die
Umwandlung aus `unique_ptr` machen zwei Allokationen: das Objekt und einen
Kontrollblock. Gemessen mit libstdc++ (GCC 13.3, 64 Bit), über ein
überschriebenes `operator new`: Kontrollblock 24 Bytes (vptr, zwei Zähler,
Zeiger), bei einem `T` von 100 Bytes also `new 100` und `new 24`.
`make_shared` (C++11) macht eine Allokation von 120 Bytes. Viele kleine
Kontrollblöcke zwischen langlebigen Daten können einen einfachen
First-Fit-Heap fragmentieren (newlib, FreeRTOS `heap_4`). Desktop-Allocatoren
mit Größenklassen (glibc, Windows Low-Fragmentation Heap) vertragen das in
der Regel gut. Gegenmittel: `std::allocate_shared` (C++11) mit einem
Pool-Allocator, oder kein `shared_ptr`. Der Haken bei `make_shared`: Solange
ein `weak_ptr` lebt, bleibt der ganze Block belegt, auch der Speicher des
schon zerstörten Objekts.

# Diskussionspunkte (Trainer)

**„Das ist mir zu kompliziert.“** Zustimmen, teilweise: Die Komplexität
dieses Themas entsteht erst mit Zustand im Deleter, und der ist selten. 90
Prozent der Deleter sind zustandslos, und dann gilt alles aus Baustein 01
ohne Einschränkung. Wichtiger: Die Komplexität ist nicht neu. In C muss man
sich bei `pool_give(pool, buf)` auch merken, welcher Puffer zu welchem Pool
gehört, nur steht es nirgends. Hier steht es im Typ und im Objekt.

**„Dann nehme ich halt `shared_ptr`, da muss ich nicht nachdenken.“**
Gegenfrage: Wer außer `acquire` und seinem Aufrufer besitzt den Puffer? Dazu
F6: Der Pool war eingeführt worden, um den Heap zu vermeiden, und
`shared_ptr` holt ihn über den Kontrollblock zurück.

**„Woher soll ich wissen, ob mein Compiler LWG 3548 umsetzt?“** Richtige
Frage, ehrliche Antwort: ausprobieren. Ein Move-only-Deleter und eine
Umwandlung, drei Zeilen, auf jeder Toolchain im Zoo einmal bauen. Das ist
eine gute Hausaufgabe für die Teilnehmer, weil sie die Toolchains kennen.

**Abschlussfrage:** Habt Ihr in Euren Projekten Freigabefunktionen mit mehr
als einem Parameter, etwa `free(pool, p)` oder `close(dev, handle)`? Das
sind die Stellen, an denen Deleter mit Zustand gebraucht werden.

# Zurückbauen

Für die Teilnehmerfassung:

- Kapitel 1 „Zu dieser Fassung“ ersetzen durch zwei Sätze Einordnung und
  den Verweis aufs Konzeptheft.
- Alle Absätze mit **Antwort:**, **Lösung:** und **Vorführen:** streichen.
- Kapitel „Diskussionspunkte (Trainer)“ streichen. Die Abschlussfrage kann
  bleiben.
- Bei den Stolpersteinen 1, 2 und 6 den Verweis auf die Übungen lassen,
  weil die Lösung dort sonst vorweggenommen würde. Nach meiner Einschätzung
  sollten die Stolpersteine erst nach den Übungen ausgeteilt werden, sonst
  verraten 1 und 2 die Übungen A und C.
- Die Lösungsdateien `uebung-c-loesung.cpp` und die Lösungsteile in
  `uebung-b-d-groesse-und-get-deleter.cpp` gehören nach `solution/`, nicht
  in das, was ausgeteilt wird.
- Dieses Kapitel „Zurückbauen“ streichen.
