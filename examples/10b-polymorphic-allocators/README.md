# 10b polymorphic-allocators

Ein Demo, keine Übung. Das Kapitel ergänzt 10-cpp17-delta um ein
Bibliotheksthema, das für Umgebungen mit eingeschränkter oder verbotener
dynamischer Allokation wichtig ist: `<memory_resource>` (C++17).

## Worum es geht

Ein Standardcontainer braucht Speicher. Woher er ihn bekommt, entscheidet
sein Allokator. In C++98 ist das der zweite Template-Parameter:
`std::vector<int, MyAlloc<int>>`. Das hat drei Folgen, die in der Praxis
dazu geführt haben, dass kaum jemand eigene Allokatoren benutzt hat:

1. **Die Allokationsstrategie ist Teil des Typs.** `std::vector<int>` und
   `std::vector<int, PoolAlloc<int>>` sind verschiedene Typen. Eine
   Funktion, die `const std::vector<int>&` nimmt, nimmt den zweiten nicht.
   Wer die Strategie ändert, ändert jede Signatur, durch die der Container
   läuft, oder macht alles zum Template.
2. **Zustand war in C++98 praktisch verboten.** Der Standard erlaubte
   Implementierungen anzunehmen, dass alle Allokatoren eines Typs gleich
   sind. Ein Allokator, der auf „seinen“ Puffer zeigt, war damit nicht
   portabel. Erst C++11 hat zustandsbehaftete Allokatoren sauber geregelt
   (`allocator_traits`, `propagate_on_container_*`).
3. **Verschachtelte Container vergessen den Allokator.** Ein
   `vector<string, A>` gibt `A` nicht an die Strings weiter, die bleiben auf
   dem Heap. Dafür gibt es seit C++11 `std::scoped_allocator_adaptor`, das
   kaum jemand kennt.

C++17 löst das mit einer Idee: **Es gibt nur noch einen Allokatortyp,
`std::pmr::polymorphic_allocator<T>`. Er hält einen Zeiger auf eine
`std::pmr::memory_resource`, und die Ressource entscheidet zur Laufzeit,
woher der Speicher kommt.** Die Strategie steckt nicht mehr im Typ des
Containers, sondern in dem Objekt, das man ihm beim Konstruieren mitgibt.

„pmr“ heißt *polymorphic memory resource*. Polymorph ist die Ressource,
nicht der Container: `memory_resource` ist eine Klasse mit virtuellen
Funktionen.

## Wie es funktioniert

Drei Teile, alle in `<memory_resource>`, Namensraum `std::pmr`:

**`memory_resource`** ist die Schnittstelle. Sie hat drei öffentliche,
nicht virtuelle Funktionen, die je an eine private virtuelle weiterreichen:

| öffentlich | virtuell, wird überschrieben |
|---|---|
| `allocate(bytes, alignment)` | `do_allocate` |
| `deallocate(p, bytes, alignment)` | `do_deallocate` |
| `is_equal(other)` | `do_is_equal` |

Das ist im Kern eine Tabelle mit drei Funktionszeigern, wie man sie in C
für austauschbare Treiber baut. Anders als `malloc` bekommt die Ressource
auch beim Freigeben die Größe und die Ausrichtung mitgeteilt. Sie muss sich
nichts merken.

**`polymorphic_allocator<T>`** ist der Allokator, den die Container
benutzen. Er ist so groß wie ein Zeiger und leitet jedes `allocate(n)` als
`resource->allocate(n * sizeof(T), alignof(T))` weiter. Ohne Angabe nimmt
er die Standard-Ressource (`get_default_resource()`, anfangs
`new_delete_resource()`).

**Die Container-Aliasse** sparen das Hinschreiben des Allokators:

```cpp
namespace std::pmr {
    template <class T> using vector = std::vector<T, polymorphic_allocator<T>>;
    using string = std::basic_string<char, std::char_traits<char>, polymorphic_allocator<char>>;
    // ebenso deque, list, forward_list, map, set, multimap, multiset,
    // unordered_map, unordered_set, ..., wstring, u16string, u32string
}
```

Ein `std::pmr::vector<int>` ist also ein ganz normaler `std::vector`, nur
mit einem anderen zweiten Template-Argument. Alle Algorithmen, Iteratoren
und Memberfunktionen sind dieselben.

### Die mitgelieferten Ressourcen

| Ressource | Verhalten | thread-safe |
|---|---|---|
| `new_delete_resource()` | `::operator new` / `::operator delete`, also der Heap. Standard. | ja |
| `null_memory_resource()` | gibt nie Speicher heraus, `allocate` wirft `std::bad_alloc` | ja |
| `monotonic_buffer_resource` | verteilt einen Puffer von vorn nach hinten. `deallocate` tut nichts. Freigegeben wird alles auf einmal, mit `release()` oder im Destruktor. | nein |
| `unsynchronized_pool_resource` | Pools mit festen Blockgrößen, freigegebene Blöcke werden wiederverwendet | nein |
| `synchronized_pool_resource` | dasselbe mit interner Sperre | ja |

`null_memory_resource()` und `new_delete_resource()` sind Funktionen, die
einen Zeiger auf ein Objekt mit statischer Lebensdauer liefern. Die anderen
drei sind Klassen, von denen man selbst Objekte anlegt.

Jede Ressource außer den beiden globalen hat eine **upstream-Ressource**:
Woher sie Speicher holt, wenn ihr eigener nicht reicht. Standard ist
wieder `get_default_resource()`. Daraus baut man Ketten: Pool über
Monoton-Puffer über `null_memory_resource()` heißt „Blöcke wiederverwenden,
alles aus diesem einen Puffer, und wenn der voll ist, Fehler statt Heap“.

### Der Weg einer Allokation

```text
samples.push_back(x)
  -> polymorphic_allocator<int>::allocate(n)
       -> memory_resource::allocate(n * 4, 4)          nicht virtuell
            -> monotonic_buffer_resource::do_allocate   virtuell
                 Puffer reicht?  ja:   Zeiger in den Puffer
                                 nein: upstream->allocate(...)
                                         null_memory_resource: throw std::bad_alloc
```

Der Preis ist ein indirekter Aufruf je Allokation, nicht je Elementzugriff.
Gemessen am Aufwand von `malloc` ist das wenig. Wer pro Element allokiert
(Liste, `map`), zahlt ihn pro Element.

## Die Denkumstellung

- Vorher: „Dieser Vektor darf nicht auf den Heap“ steht im Kommentar, oder
  der Vektor wird durch ein statisches Array mit Zähler ersetzt. Ob irgendwo
  doch `new` aufgerufen wird, sieht man erst im Linker-Map oder im Feld.
- Jetzt: Der Container bekommt beim Konstruieren gesagt, woher sein
  Speicher kommt. Mit `null_memory_resource()` als letzter Instanz ist
  „kein Heap“ keine Hoffnung mehr, sondern wird geprüft: Wer mehr will,
  bekommt einen Fehler statt stillen Heap.
- Die Strategie ist nicht im Typ. Eine Funktion mit
  `const std::pmr::vector<int>&` nimmt Vektoren aus jedem Puffer, Pool oder
  Heap. Das ist der Unterschied zu C++98-Allokatoren.

**Ehrlich zum roten Faden:** pmr holt die *Strategie* aus dem Typ heraus,
und mit ihr ein Stück ownership. Der Allokator hält einen rohen,
nicht besitzenden Zeiger auf die Ressource. Dass die Ressource länger lebt
als jeder Container, der sie benutzt, steht in keinem Typ. Das ist wieder
Disziplin, abgesichert nur durch die Deklarationsreihenfolge im Block.
Vergleich mit 03-deleter: Dort steckt der Deleter im Typ von `unique_ptr`
und lebt im Zeigerobjekt selbst. Hier ist es umgekehrt, mit Absicht, weil
sonst wieder jeder Container einen eigenen Typ hätte. Man tauscht Typsicherheit
der lifetime gegen austauschbare Strategie.

## Beispiel

### demo: Ein Vektor auf einem Stack-Puffer

Pfad: [`demo`](demo/main.cpp)

Drei Zeilen bauen die Kette auf:

```cpp
std::array<std::byte, 256> buffer{};                               // der Speicher
std::pmr::monotonic_buffer_resource pool{buffer.data(), buffer.size(),
                                         std::pmr::null_memory_resource()};  // die Ressource
std::pmr::vector<int> samples{&pool};                              // der Container
```

Danach ist `samples` ein gewöhnlicher Vektor. Das Demo hängt sechs Werte
an und gibt nach jedem `push_back` aus, wo die Daten liegen, gemessen als
Abstand vom Anfang des Puffers:

```text
size 1, capacity 1, Daten bei buffer + 0
size 2, capacity 2, Daten bei buffer + 4
size 3, capacity 4, Daten bei buffer + 12
size 4, capacity 4, Daten bei buffer + 12
size 5, capacity 8, Daten bei buffer + 28
size 6, capacity 8, Daten bei buffer + 28
Mittelwert Puffer: 102
Mittelwert Heap:   8
reserve(100): std::bad_alloc, Puffer erschoepft
```

Was man daran sieht:

- **Die Daten liegen im Puffer.** Jeder Offset ist kleiner als 256. Kein
  Byte kommt vom Heap.
- **Der monotone Puffer gibt nichts zurück.** Beim Wachsen holt der Vektor
  einen neuen, größeren Block und gibt den alten frei. Die
  `monotonic_buffer_resource` ignoriert das Freigeben und schiebt nur ihre
  Marke weiter: 4 + 8 + 16 Byte sind verbraucht, bevor der Block mit
  Kapazität 8 bei Offset 28 beginnt. Nach sechs Werten sind 60 von 256 Byte
  belegt, davon 28 Byte Verschnitt. Deshalb gehört zu einem monotonen
  Puffer fast immer ein `reserve`.
- **Derselbe Typ geht auch mit Heap.** `on_heap` ist auch ein
  `std::pmr::vector<int>`, nur ohne Ressource im Konstruktor, also mit der
  Standard-Ressource. `average` nimmt beide, ohne Template.
- **Ist der Puffer voll, kommt ein Fehler, kein Heap.** `reserve(100)`
  braucht 400 Byte. Die Ressource fragt ihre upstream-Ressource, und
  `null_memory_resource()` wirft `std::bad_alloc`.
- **Die Reihenfolge der Deklarationen trägt.** `buffer`, dann `pool`, dann
  `samples`. Zerstört wird rückwärts: erst der Vektor, dann die Ressource,
  dann der Puffer. Vertauscht man `pool` und `samples`, gibt der Vektor im
  Destruktor Speicher an eine Ressource zurück, die nicht mehr lebt.

Die Offsets sind die von GCC 13 (libstdc++, Wachstumsfaktor 2). MSVC wächst
mit Faktor 1,5, die Kapazitäten sind dort 1, 2, 3, 4, 6, 9 und die Offsets
andere. Im Debug-Build legt die MSVC-Bibliothek nach meinem Kenntnisstand
zusätzlich ein kleines Verwaltungsobjekt für das Iterator-Debugging über
denselben Allokator an, also ebenfalls im Puffer. Das ist nicht auf den
Kursrechnern geprüft. An der Aussage ändert es nichts.

**Frage an dich:** Wo habt ihr heute ein statisches Array mit Zähler, das
eigentlich ein Vektor sein möchte, und wie stellt ihr sicher, dass es nie
überläuft?

## Was man wissen muss

**Verschachtelte Container geben die Ressource weiter.**
`polymorphic_allocator` macht *uses-allocator construction*: Legt ein
`std::pmr::vector<std::pmr::string>` ein Element an, bekommt der String
dieselbe Ressource. Bei `std::pmr::vector<std::string>` gilt das nicht, die
Strings landen auf dem Heap. Das Element muss selbst pmr-fähig sein.

**Kopieren nimmt die Ressource nicht mit.** Der Kopierkonstruktor eines
pmr-Containers benutzt die *Standard*-Ressource, nicht die der Quelle
(`select_on_container_copy_construction`). Wer die Kopie im selben Puffer
haben will, schreibt `std::pmr::vector<int> copy{original, &pool};`.

**Move-Konstruktion nimmt sie mit.** `std::pmr::vector<int> b{std::move(a)};`
übernimmt Puffer und Ressource von `a`, ohne zu kopieren.

**Zuweisung tauscht die Ressource nie.** Bei `a = b;` und `a = std::move(b);`
behält `a` seine Ressource (`propagate_on_container_*_assignment` ist
`false`). Haben beide dieselbe Ressource (`is_equal`), stiehlt der Move den
Puffer. Haben sie verschiedene, wird elementweise gemoved, mit neuer
Allokation in `a`s Ressource. Der Move ist dann so teuer wie eine Kopie.

**Die Standard-Ressource ist global.** `std::pmr::set_default_resource(r)`
ändert sie für alle pmr-Objekte, die ab dann ohne Ressource angelegt
werden, programmweit. Gewöhnliche `std::vector` und `new` betrifft das
nicht. Ein nützlicher Trick in Tests: am Anfang
`set_default_resource(null_memory_resource())`. Jeder pmr-Container, dem
jemand die Ressource vergessen hat, fällt dann sofort auf.

**Monoton heißt: freigeben erst am Ende.** Passt zu Arbeit mit klarer
Dauer: ein Telegramm, ein Regelzyklus, eine Anfrage. Ressource am Anfang
anlegen, am Ende zerstören oder `release()` aufrufen. Passt nicht zu
Containern, die lange leben und ständig wachsen und schrumpfen; dafür sind
die Pool-Ressourcen da.

**Ist der eigene Puffer voll, wird er nicht überschrieben.** Die
`monotonic_buffer_resource` holt dann einen *neuen* Block bei upstream,
jeder folgende größer als der letzte. Mit dem Standard als upstream ist
das der Heap. Deshalb im eingeschränkten Umfeld `null_memory_resource()`
ausdrücklich angeben.

**Eine eigene Ressource** schreibt man, indem man von
`std::pmr::memory_resource` ableitet und die drei `do_`-Funktionen
überschreibt. Das ist die eine Stelle, an der man um Vererbung nicht
herumkommt; sie dient hier als Schnittstelle, nicht als Hierarchie. Typische
Fälle: einen vorhandenen Firmen-Pool oder einen RTOS-Speicherbereich
anbinden, oder Allokationen zählen und protokollieren.

```cpp
class CountingResource : public std::pmr::memory_resource {
public:
    explicit CountingResource(std::pmr::memory_resource* upstream) : upstream_{upstream} {}
    auto bytes_in_use() const -> std::size_t { return in_use_; }
private:
    auto do_allocate(std::size_t bytes, std::size_t align) -> void* override {
        void* p = upstream_->allocate(bytes, align);  // wirft, bevor gezaehlt wird
        in_use_ += bytes;
        return p;
    }
    auto do_deallocate(void* p, std::size_t bytes, std::size_t align) -> void override {
        upstream_->deallocate(p, bytes, align);
        in_use_ -= bytes;
    }
    auto do_is_equal(const std::pmr::memory_resource& other) const noexcept -> bool override {
        return this == &other;
    }
    std::pmr::memory_resource* upstream_;
    std::size_t in_use_ = 0;
};
```

**C++20 hat nachgelegt:** `polymorphic_allocator<>` mit `std::byte` als
Standardargument, dazu `allocate_bytes`, `allocate_object` und
`new_object`/`delete_object`, um auch einzelne Objekte über eine Ressource
anzulegen. In C++17 gibt es das nicht.

## Stolpersteine

**Ressource stirbt vor dem Container.** Undefined behavior, und der
Compiler warnt nicht. Häufigste Form: Ressource als lokale Variable in
einer Funktion, Container als Member oder Rückgabewert. Faustregel: Die
Ressource wird im selben oder in einem äußeren Block angelegt wie alle
Container, die sie benutzen, und vor ihnen.

**`std::pmr::vector<int>` ist kein `std::vector<int>`.** Bestehende
Schnittstellen mit `const std::vector<int>&` nehmen ihn nicht. Was nur
lesen will, nimmt besser Iteratoren oder Zeiger plus Länge (in C++17 ohne
`std::span`; vergleiche die eigene `Span` aus 07). Eine schrittweise
Umstellung muss das einplanen.

**Ohne Exceptions wird aus `bad_alloc` ein Abbruch.** `null_memory_resource`
und alle Container melden Speichermangel mit `std::bad_alloc`. Mit
`-fno-exceptions` ruft libstdc++ an dieser Stelle `abort()` auf. Bei MSVC
mit `_HAS_EXCEPTIONS=0` endet es nach meinem Kenntnisstand ebenfalls im
Abbruch (nicht geprüft). Das ist besser als stiller Heap, aber kein
Fehlerpfad. Wer ohne Exceptions arbeitet, prüft vorher: `reserve` auf eine
bekannte Obergrenze am Anfang, danach `size() < capacity()` vor jedem
`push_back`. Ein `vector` ohne Exceptions bleibt ein Vertrag, kein Typ.

**Monotone und unsynchronisierte Ressourcen sind nicht thread-safe.**
Zwei Threads, eine `monotonic_buffer_resource`: data race, undefined
behavior (siehe 09). Entweder eine Ressource je Thread oder
`synchronized_pool_resource`.

**`swap` zweier Container mit verschiedenen Ressourcen** ist undefined
behavior. `std::swap` und Member-`swap` prüfen das nicht.

**Verschnitt durch Ausrichtung.** Der monotone Puffer richtet jede
Allokation auf die verlangte Ausrichtung aus. Wer `char`- und
`double`-Container mischt, verliert ein paar Byte je Wechsel. Beim
Dimensionieren eines Puffers großzügig rechnen oder messen
(`CountingResource` oben).

**`std::pmr::string` und SSO.** Kurze Strings liegen bei allen drei großen
Implementierungen im String-Objekt selbst (small string optimization) und
allokieren gar nicht. Wer mit kurzen Testdaten misst, sieht keinen
Unterschied zwischen Puffer und Heap.

## Welche Toolchain was kann

| | `<memory_resource>` ab |
|---|---|
| GCC (libstdc++) | 9.1 (laut libstdc++-Statusseite). GCC 6 bis 8 haben nur `<experimental/memory_resource>` aus dem Library Fundamentals TS, ohne die Puffer- und Pool-Ressourcen. |
| MSVC | 19.13 (VS 2017 15.6), nach meinem Kenntnisstand |
| Clang mit libc++ | 16, nach meinem Kenntnisstand. Clang mit libstdc++ wie GCC. |

Prüfen im Code: `__has_include(<memory_resource>)` und das Feature-Test-Makro
`__cpp_lib_memory_resource` (Wert `201603L`).

Für den Compiler-Zoo heißt das: `pmr` ist eine Bibliotheksfrage, keine
Sprachfrage. Ein GCC 7 oder 8 übersetzt C++17, hat aber keine
`std::pmr`-Container.

## Diskussionspunkte

**„Wir haben schon eigene Pools.“** Gut, dann ist pmr der Stecker dafür.
Eine eigene `memory_resource` um den vorhandenen Pool, und alle
Standardcontainer können ihn benutzen, ohne dass jemand einen eigenen
Allokator-Typ durch die Schnittstellen ziehen muss.

**„Ein virtueller Aufruf pro Allokation ist zu teuer.“** Pro Allokation,
nicht pro Zugriff. Wer im Echtzeitpfad allokiert, hat ein anderes Problem
als den indirekten Aufruf. Mit `reserve` am Anfang eines Zyklus allokiert
der Pfad danach gar nicht mehr.

**„Bei uns gibt es keinen Heap, also keine Container.“** Mit einem
statischen oder Stack-Puffer und `null_memory_resource()` als upstream gibt
es Container ohne Heap. Ob das in eurem Projekt erlaubt ist, hängt an der
Regel dahinter: Heißt „kein Heap“ „kein unbegrenzter Speicher“ oder
„keine Allokation zur Laufzeit“? Gegen das erste hilft pmr, gegen das
zweite nur `reserve` in der Initialisierungsphase.

**„Lebensdauer ist wieder Disziplin. Ist das nicht ein Rückschritt?“**
Ja, an dieser einen Stelle. pmr ist ein bewusster Tausch: eine Regel
(„Ressource vor den Containern anlegen“) gegen austauschbare Strategien
ohne Typexplosion. Die Regel ist einfach, lokal und mit der
Deklarationsreihenfolge im Block durchsetzbar. Die Alternative war ein
Template-Parameter in jeder Schnittstelle.
