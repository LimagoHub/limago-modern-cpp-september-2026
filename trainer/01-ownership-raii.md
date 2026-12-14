# 01-ownership-raii — Trainerfassung

*Vollständige Fassung mit Antworten, ausgearbeiteter Übung und Hinweisen
für die Durchführung. Alles, was nur für den Trainer ist, steht in Blöcken
mit der Überschrift **Für den Trainer**. Die Teilnehmerfassung entsteht,
indem man diese Blöcke und den Abschnitt „Übung: Lösung“ entfernt.*

*Geprüft: Übungscode (start, solution, Zusatz) mit GCC 13.3 unter Linux,
`-std=c++17 -Wall -Wextra -Wpedantic -O2`, warnungsfrei und mit der
angegebenen Ausgabe. Nicht geprüft: MinGW-GCC 13.1 und MSVC.*

## Worum es geht

Jede Ressource im Programm hat einen Besitzer: die eine Stelle, die dafür
verantwortlich ist, sie genau einmal wieder freizugeben. Ein Dateihandle, ein
Puffer, eine Verbindung, eine Sperre. Benutzen dürfen viele, aufräumen muss
genau einer.

Im klassischen C++ steht dieser Besitzer nirgends im Code. Ein `FILE*` sieht
gleich aus, ob er Eigentum bedeutet oder nur Zugriff. Wer freigibt, steht im
Kommentar, im Funktionsnamen (`open`/`close`, `create`/`destroy`) oder im Kopf
dessen, der die Funktion geschrieben hat. Der Compiler weiß davon nichts und
kann deshalb auch nichts prüfen.

In diesem Baustein wird der Besitzer ein Objekt. Die Ressource lebt so lange
wie dieses Objekt, und die Freigabe steht im Destruktor, also genau einmal.
Dafür gibt es zwei Wege: `std::unique_ptr` mit eigenem Deleter (C++11) für
alles, was eine C-API mit Paar aus Beschaffen und Freigeben hat, und eine
kleine eigene RAII-Klasse für alles andere. Beides kommt ohne Exceptions und
ohne dynamische Allokation aus. Der Destruktor läuft bei `return` genauso wie
bei `throw`, und `unique_ptr` selbst fordert keinen Speicher an.

#### Für den Trainer

- Den Begriff RAII erst nach dem ersten Beispiel nennen. Vorher klingt er
  nach Theorie, nachher ist er nur noch ein Name für das, was die Gruppe
  gerade gesehen hat.
- Die beiden Sätze „ohne Exceptions“ und „ohne dynamische Allokation“ früh
  sagen. Das sind die zwei Einwände, mit denen die hardwarenahen Teams in den
  Baustein gehen. Wer sie nicht vorwegnimmt, hört sie bei jedem Beispiel neu.
- „Besitzer“ und „Zugriff“ konsequent auseinanderhalten, auch in der eigenen
  Sprache. Ein „gehört dem“ für einen Zeiger, der nur beobachtet, verwischt
  genau die Unterscheidung, um die es geht.

## Die Denkumstellung

Die alte Frage beim Lesen und Schreiben einer Funktion lautet: *Ist an jedem
Ausgang aufgeräumt?* Um sie zu beantworten, zählt man `return`s, verfolgt
Fehlerpfade und vergleicht Cleanup-Blöcke. Die Antwort gilt nur für den
heutigen Stand der Funktion. Der nächste zusätzliche Fehlerzweig stellt sie
neu, und zwar jemandem, der die Funktion nicht geschrieben hat.

Die neue Frage lautet: *Wem gehört diese Ressource?* Sie wird einmal
beantwortet, an der Stelle, an der die Ressource entsteht, und die Antwort
steht im Typ. Danach gibt es keine Ausgänge mehr, an denen man etwas
vergessen kann. Ein früher `return` ist kein Risiko mehr, sondern der
Normalfall.

Drei Verschiebungen gehören dazu:

- **Aufräumcode wandert von den Ausgängen zur Beschaffung.** Vorher stand
  `fclose` an jedem Ausgang. Nachher steht es einmal im Deleter, und die
  Funktion enthält gar keinen Aufräumcode mehr.
- **Die Reihenfolge der Freigabe ist keine Disziplin mehr.** Lokale Objekte
  werden in umgekehrter Reihenfolge ihrer Konstruktion zerstört. Das
  garantiert die Sprache, nicht der Entwickler.
- **Zugriff und Eigentum werden getrennt.** `f.get()` gibt den rohen Zeiger
  für Aufrufe an C-APIs heraus. Der Empfänger darf ihn benutzen, aber nicht
  freigeben und nicht aufbewahren. Ein Rohzeiger ist weiterhin richtig, er
  besitzt nur nichts mehr.

Kurz: Man hört auf, Ausgänge zu prüfen, und fängt an, Besitzer festzulegen.

#### Für den Trainer

Der häufigste Widerstand an dieser Stelle ist nicht technisch, sondern
„Single Exit“: Viele Teams haben eine Codierrichtlinie (oft aus MISRA-Zeiten),
nach der eine Funktion genau einen `return` hat, und dazu die `goto
cleanup`-Konvention. Beides war unter C die richtige Antwort auf genau das
Problem dieses Bausteins. Die Regel hat ihren Grund verloren, sobald die
Freigabe im Destruktor steht. Das so sagen, nicht „die Regel ist falsch“.

Ob eine Kundenrichtlinie Single Exit vorschreibt, vor dem Seminar klären.
Wenn ja, ist das ein Thema für den Auftraggeber, nicht für die Teilnehmer.

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt mit `before/` und `after/`
und kann einzeln weitergegeben werden.

### a-file: Datei lesen (`FILE*`)

Pfad: [`a-file/before`](../examples/01-ownership-raii/a-file/before/main.cpp), [`a-file/after`](../examples/01-ownership-raii/a-file/after/main.cpp)

`read_header` öffnet eine Datei und prüft die Kopfzeile. In `before`
steckt das `FILE*` in einer Klasse `TextFile` im C++98-Stil, mit `open()`
und `close()`, aber ohne schließenden Destruktor: Die Klasse wird kopiert,
und jede Kopie würde dasselbe Handle schließen. Im Fehlerpfad (leere Datei,
falscher Kopf) fehlt das `close()`. Ein Zähler zeigt es: nach den vier
Aufrufen sind zwei Handles offen. Nichts im Code sagt, wer für das
Schließen zuständig ist.

In `after` hält ein `unique_ptr<FILE, FileCloser>` das Handle. `read_header`
enthält kein `fclose`, der Zähler bleibt bei 0, egal welcher Pfad genommen wird.

```cpp
using FilePtr = std::unique_ptr<FILE, FileCloser>;
FilePtr f = tracked_fopen(path, "r");
if (!f) return false;   // früher Ausstieg ist jetzt sicher
```

Frage im Seminar: Wo steht, wer die Datei schließt?

#### Für den Trainer: Antwort

**In `before`: nirgends.** `TextFile` hat ein `close()`, aber dass der
Benutzer es aufrufen muss, steht nicht im Typ. Wer `read_header` liest, muss
jeden `return` einzeln prüfen. Das Ergebnis dieser Prüfung steht danach
wieder nirgends.

**Warum hat `TextFile` keinen Destruktor, der schließt?** Die Frage kommt,
und sie ist der eigentliche Punkt. RAII gab es schon in C++98, ein
Destruktor hätte das Leck hier verhindert. Aber eine kopierbare Klasse mit
schließendem Destruktor schließt dasselbe Handle zweimal, sobald sie kopiert
wird: bei Rückgabe per Wert, in einem `std::vector`, bei einer
versehentlichen Übergabe per Wert. Die Abhilfe in C++98 ist ein privater
Kopierkonstruktor, und dann kann man das Objekt weder zurückgeben noch in
einen Container legen. Viele Projekte haben sich deshalb für `close()` von
Hand entschieden. Erst Move (03) löst das: nicht kopierbar, aber
verschiebbar. `unique_ptr` ist genau das. Hier nur anreißen, nicht
ausführen.

**In `after`: im Typ, und zwar dreifach.**

- *Wer:* die Variable `f`. Sie ist vom Typ `FilePtr`, also Besitzer.
- *Wie:* `FileCloser`, der Deleter im zweiten Typparameter.
- *Wann:* am Ende des Scopes von `f`, auf jedem Weg hinaus.

Dazu kommt ein vierter Punkt, den die Gruppe meist übersieht: Wenn
`tracked_fopen` in `after` selbst `FilePtr` zurückgibt, sagt schon die
*Signatur*, dass der Aufrufer Eigentum bekommt. Die Pflicht steht dann nicht
mehr in der Dokumentation der Funktion, sondern in ihrem Rückgabetyp.

**Erwartbare Antworten aus der Gruppe:**

- „Im Destruktor von `unique_ptr`.“ Richtig, aber zu kurz. Nachfragen:
  Woher weiß der Destruktor, *was* er aufrufen soll? Damit ist man beim
  Deleter.
- „Steht doch im Kommentar / jeder weiß, dass man `fopen` mit `fclose`
  schließt.“ Zustimmen, und dann zeigen, dass in `before` zwei Handles offen
  sind, obwohl es jeder weiß.

### b-cleanup: Mehrere Ressourcen (`goto`-Kaskade)

Pfad: [`b-cleanup/before`](../examples/01-ownership-raii/b-cleanup/before/main.cpp), [`b-cleanup/after`](../examples/01-ownership-raii/b-cleanup/after/main.cpp)

`send_report` öffnet eine Datei, legt einen Puffer an und öffnet eine
Verbindung. Jeder Schritt kann scheitern. In `before` steht vor jedem
`return` der Cleanup, in umgekehrter Reihenfolge der Beschaffung. Später kommt
ein zweites Senden dazu. Der neue Fehlerzweig kopiert den Cleanup, aber das
`conn_close` fehlt. Die Verbindung bleibt offen. Der Zähler zeigt es nur im
letzten Aufruf (`fail_at=2`). Die anderen drei Fälle sehen korrekt aus.

In `after` hat jede Ressource einen Besitzer-Typ (`FilePtr`, `BufPtr`,
`ConnPtr`). Die Funktion enthält nur noch frühe `return false`. Die Reihenfolge
der Freigabe ist die umgekehrte Reihenfolge der Deklaration, das garantiert die
Sprache.

```cpp
FilePtr f{std::fopen(path, "r")};
if (!f) return false;
ConnPtr conn{conn_open()};
if (conn_send(conn.get(), buf.get(), n, fail) != 0) return false;  // kein Cleanup nötig
```

Frage im Seminar: Welcher `return` räumt nicht alles auf?

#### Für den Trainer: Antwort

*Die Antwort folgt der Beschreibung oben. Den Code von b-cleanup kenne ich
nicht im Wortlaut; Zeilenangaben bitte am Code ergänzen.*

**Der `return` im Fehlerzweig des zweiten `conn_send`.** Er wurde später
hinzugefügt, sein Cleanup ist von einem älteren Zweig kopiert, und dabei
fehlt `conn_close`. Sichtbar wird das nur mit `fail_at=2`.

**Wie man die Frage im Seminar stellt:** `before` zeigen, ohne die Ausgabe
des Zählers, und die Gruppe zwei Minuten suchen lassen. Dann fragen, wer
sicher ist. Erfahrungsgemäß finden es einige, aber selten alle, und kaum
jemand ist sich sicher. Erst dann die Ausgabe zeigen.

**Die eigentliche Pointe** ist nicht der Fehler, sondern zwei Beobachtungen:

1. Drei von vier Testfällen sind grün. Der Fehler sitzt in genau dem Pfad,
   den im Projektalltag niemand testet.
2. Der Fehler ist nicht beim ersten Schreiben entstanden, sondern bei einer
   Änderung. Der Autor der Funktion hätte ihn vermutlich nicht gemacht.

**In `after` ist die Frage sinnlos.** Kein `return` räumt etwas auf, also
kann auch keiner etwas vergessen. Diese Umkehrung explizit aussprechen: Die
Frage „welcher `return` ist falsch?“ gibt es in der neuen Fassung nicht mehr.

**Nachfrage, die sich lohnt:** Was passiert in `after`, wenn ein fünfter
Fehlerzweig dazukommt? Antwort: eine Zeile `if (...) return false;`, sonst
nichts.

### c-facade-table: Besitzen und benutzen in einer Klasse

Pfad: [`c-facade-table/demo`](../examples/01-ownership-raii/c-facade-table/demo/main.cpp), Klasse in [`facade/Table.h`](../examples/01-ownership-raii/c-facade-table/demo/facade/Table.h)

Vorlage: Kurs Design Patterns (Dezember 2026), Tag 3, Facade. Übernommen
mit drei Änderungen: Die Daten sind in `Database.h` eingebettet statt aus
einer CSV-Datei gelesen, weil die CMake-Vorlage für alle Teilprojekte gleich
ist und kein `DATA_FILE` setzt. `virtual ~Table()` ist entfallen, weil
`Table` keine Basisklasse ist und der Kurs ohne Vererbung auskommt. Und
`getZeile()` ist entfallen, siehe unten.

*Geprüft: GCC 13.3 unter Linux, `-std=c++17 -Wall -Wextra -Wpedantic -O2`,
warnungsfrei; mit AddressSanitizer und UBSan ohne Befund. Nicht geprüft:
MinGW-GCC 13.1 und MSVC.*

**Frage: Woran erkennt man, welcher Zeiger besitzt und welcher nur
benutzt?**

Antwort: am Typ. `std::unique_ptr<db::Statement>` besitzt,
`db::Statement&` benutzt. Ein roher Zeiger `db::Statement*` hätte dieselbe
Bedeutung wie die Referenz, nur mit „kann null sein“. Die Regel für die
Gruppe: Ein roher Zeiger oder eine Referenz ist nicht verboten, sondern
bedeutet „gehört mir nicht“. Verboten ist ein roher Zeiger, der besitzt,
also einer, auf den irgendwann jemand `delete` oder `free` anwenden muss.

**Frage: Was ginge schief, wenn man `connection` und `resultSet` in der
Deklaration vertauscht?**

Antwort: In dieser Simulation nichts Sichtbares, weil die Daten über
`std::shared_ptr<const Database>` gemeinsam besessen werden und jedes Objekt
sie am Leben hält. In einer echten Datenbank-API hängt das ResultSet an
seinem Statement und das Statement an seiner Verbindung, oft über rohe
Handles. Member werden in umgekehrter Deklarationsreihenfolge zerstört.
Steht `connection` zuletzt in der Deklaration, wird die Verbindung zuerst
geschlossen, und das ResultSet greift danach auf eine geschlossene
Verbindung zu. Die Reihenfolge der Member ist also Teil der Korrektheit und
gehört kommentiert, wie in `Table.h`.

Was zu besprechen ist:

- `Table` hat keinen Destruktor, keinen Kopierschutz und keine
  Move-Operationen. Kopieren ist trotzdem verboten, weil `unique_ptr` nicht
  kopierbar ist. Rule of Zero, bevor sie in 03 ihren Namen bekommt.
- Lazy Initialization mit `unique_ptr`: Der leere Zeiger ist der Zustand
  „noch nicht angelegt“. Kein zusätzliches Flag, keine Gefahr, dass Flag und
  Zeiger auseinanderlaufen.
- Die Fabrikfunktionen im Untersystem (`getConnection`, `createStatement`,
  `executeQuery`) geben `std::unique_ptr` zurück. Das ist der Vertrag „das
  gehört jetzt dir“ in der Signatur. In einer C-API stünde dort ein roher
  Zeiger und im Handbuch, welche `_free`-Funktion ihn freigibt.
- `std::optional<db::ResultSetMetaData>` für die Metadaten: Wert statt
  Heap. Vorgriff auf 02, nur erwähnen.
- Der Fehlerfall in `main`: `executeQuery` wirft, nachdem Connection und
  Statement schon angelegt sind. Beide werden beim Verlassen des `try`
  freigegeben. Vorgriff auf 05.
- `const std::string sql_` als Member verhindert die Move-Zuweisung von
  `Table`. Für das Beispiel egal, als Muster aber nicht empfehlenswert.
  Kommt in 03 wieder.

**Fehler in der Vorlage (behoben):** In der Fassung im Design-Pattern-Kurs
ruft `getZeile()` sich in ihrer Schleife selbst auf (`getZeile()[...]`
statt `zeile[...]`). Das ist eine Endlosrekursion, das Programm stürzt mit
einem Stack Overflow ab, sobald `next()` die erste Zeile übernimmt (unter
Linux nachvollzogen: Segmentation fault). Hier greifen `exchangeData` und
`getString` direkt auf `zeile` zu. Die Vorbelegung mit `"/*Empty*/"`, die
`getZeile()` wohl leisten sollte, ist entfallen. Wer eine Spalte vor dem
ersten `next()` liest, bekommt von `zeile.at()` eine `std::out_of_range`.

## Übung

Pfad: `exercises/01-ownership-raii/` mit `task.md`, `start/`, `solution/`, `solution-zusatz/`

**Ausgangslage.** Eine kleine C-API für ein Messgerät, wie sie in den
Projekten vorkommt:

```cpp
Device* dev_open(const char* port, int fail_at);   // 0 bei Fehler
void    dev_close(Device* d);
int     dev_read(Device* d, uint8_t* out, std::size_t n);   // < 0 bei Fehler
```

Der Parameter `fail_at` gehört zur Simulation: `0` heißt „Gerät nicht da“,
ein Wert `k` heißt „der k-te Lesezugriff scheitert“.

Die Funktion `capture(port, file, fail_at)` öffnet das Gerät, öffnet eine
Ausgabedatei und liest in einer Schleife vier Blöcke vom Gerät in die Datei.
Sie ist im klassischen Stil geschrieben. `main` ruft sie mit vier Fällen auf
und gibt am Ende aus, wie viele Geräte und Dateien noch offen sind.

**Aufgabe, in drei Schritten:**

1. Finde nur durch Lesen den Fehlerausgang, der etwas offen lässt. Erst
   danach bauen und laufen lassen. Notiere, wie lange du gesucht hast.
2. Führe für `Device*` einen Besitzer-Typ ein: einen `unique_ptr` mit eigenem
   Deleter als Funktionsobjekt. Für die Datei genauso, mit `tracked_fclose`.
3. Schreibe `capture` so um, dass kein `dev_close` und kein `tracked_fclose`
   mehr in der Funktion steht. Die letzte Zeile der Ausgabe muss
   `offen: 0 Geraete, 0 Dateien` lauten.

Die simulierte API oben in `main.cpp` bleibt unverändert.

**Zusatz für Schnelle:**

- Füge einen vierten Fehlerausgang hinzu: `fwrite` schreibt weniger als `n`
  Bytes. Wie viele Zeilen ändern sich in der alten Fassung, wie viele in
  deiner?
- Das Gerät soll nicht über einen Zeiger, sondern über einen `int`-Deskriptor
  angesprochen werden (`int dev_open_fd(...)`, `-1` bei Fehler). Warum passt
  `unique_ptr` hier nicht mehr direkt? Schreib eine kleine eigene
  RAII-Klasse. Kopieren soll nicht möglich sein.

#### Für den Trainer: Zeitbedarf und Ablauf

Geschätzt, nicht gemessen: 5 Minuten Schritt 1, 15 bis 20 Minuten Schritt 2
und 3, Zusatz 15 Minuten. Nachbesprechung 10 Minuten. Nach dem Piloten
nachtragen.

Die Zeitnotiz aus Schritt 1 in der Nachbesprechung abfragen. Sie ist das
stärkste Argument des Bausteins, und es kommt von den Teilnehmern selbst.

## Übung: Lösung

*Nur Trainerfassung. Im Repo unter `solution/`, wird nicht ausgeteilt.*

### Der Fehler in `start`

Der Lesefehler-Ausgang (`return -3`) schließt die Datei, aber nicht das
Gerät. Ausgabe von `start`:

```text
ok:          0
kein Geraet: -1
Datei:       -2
Lesefehler:  -3
offen: 1 Geraete, 0 Dateien
```

Der Fehler ist absichtlich unauffällig: Der Ausgang `-2` darüber schließt
das Gerät korrekt, der Ausgang `-3` schließt die Datei korrekt. Beide sehen
„vollständig“ aus, und genau so liest man sie auch.

### Code `start/main.cpp`

```cpp
// Uebung 01: Messdaten vom Geraet in eine Datei schreiben, klassischer Stil.
// Absichtlich fehlerhaft: Ein Fehlerausgang laesst etwas offen.
#include <cstddef>
#include <stdint.h>
#include <cstdio>

// --- Simulierte Geraete-API im C-Stil (nicht aendern) ---------------------
struct Device { int fail_at; int reads; };
static int g_open_devices = 0;
static int g_open_files = 0;

Device* dev_open(const char* /*port*/, int fail_at) {
    if (fail_at == 0) return 0;                       // Geraet nicht da
    ++g_open_devices;
    Device* d = new Device;
    d->fail_at = fail_at;
    d->reads = 0;
    return d;
}
void dev_close(Device* d) { --g_open_devices; delete d; }
int dev_read(Device* d, uint8_t* out, std::size_t n) {
    if (++d->reads == d->fail_at) return -1;          // Lesefehler
    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<uint8_t>(i);
    return static_cast<int>(n);
}
FILE* tracked_fopen(const char* p, const char* m) {
    FILE* f = std::fopen(p, m);
    if (f) ++g_open_files;
    return f;
}
void tracked_fclose(FILE* f) { --g_open_files; std::fclose(f); }
// ---------------------------------------------------------------------------

int capture(const char* port, const char* file, int fail_at) {
    Device* dev = dev_open(port, fail_at);
    if (!dev) return -1;
    FILE* out = tracked_fopen(file, "wb");
    if (!out) { dev_close(dev); return -2; }
    uint8_t block[64];
    for (int i = 0; i < 4; ++i) {
        int n = dev_read(dev, block, sizeof block);
        if (n < 0) { tracked_fclose(out); return -3; }
        std::fwrite(block, 1, static_cast<std::size_t>(n), out);
    }
    tracked_fclose(out);
    dev_close(dev);
    return 0;
}

int main() {
    std::printf("ok:          %d\n", capture("COM3", "capture.bin", 99));
    std::printf("kein Geraet: %d\n", capture("COM3", "capture.bin", 0));
    std::printf("Datei:       %d\n", capture("COM3", "gibt/es/nicht/x.bin", 99));
    std::printf("Lesefehler:  %d\n", capture("COM3", "capture.bin", 3));
    std::printf("offen: %d Geraete, %d Dateien\n", g_open_devices, g_open_files);
}
```

### Code `solution/main.cpp`

```cpp
// Uebung 01, Loesung: Jede Ressource hat einen Besitzer-Typ.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <memory>

// --- Simulierte Geraete-API im C-Stil (unveraendert) ----------------------
struct Device { int fail_at; int reads; };
static int g_open_devices = 0;
static int g_open_files = 0;

auto dev_open(const char* /*port*/, int fail_at) -> Device* {
    if (fail_at == 0) return nullptr;
    ++g_open_devices;
    return new Device{fail_at, 0};
}
auto dev_close(Device* d) -> void { --g_open_devices; delete d; }
auto dev_read(Device* d, std::uint8_t* out, std::size_t n) -> int {
    if (++d->reads == d->fail_at) return -1;
    for (std::size_t i = 0; i < n; ++i) out[i] = static_cast<std::uint8_t>(i);
    return static_cast<int>(n);
}
auto tracked_fopen(const char* p, const char* m) -> FILE* {
    FILE* f = std::fopen(p, m);
    if (f) ++g_open_files;
    return f;
}
auto tracked_fclose(FILE* f) -> void { --g_open_files; std::fclose(f); }
// ---------------------------------------------------------------------------

struct DeviceCloser {
    auto operator()(Device* d) const -> void { dev_close(d); }
};
using DevicePtr = std::unique_ptr<Device, DeviceCloser>;

struct FileCloser {
    auto operator()(FILE* f) const -> void { tracked_fclose(f); }
};
using FilePtr = std::unique_ptr<FILE, FileCloser>;

static_assert(sizeof(DevicePtr) == sizeof(Device*), "Deleter kostet nichts");

auto capture(const char* port, const char* file, int fail_at) -> int {
    DevicePtr dev{dev_open(port, fail_at)};
    if (!dev) return -1;
    FilePtr out{tracked_fopen(file, "wb")};   // nach dev: wird zuerst geschlossen
    if (!out) return -2;
    std::uint8_t block[64];
    for (int i = 0; i < 4; ++i) {
        int n = dev_read(dev.get(), block, sizeof block);
        if (n < 0) return -3;
        std::fwrite(block, 1, static_cast<std::size_t>(n), out.get());
    }
    return 0;
}

auto main() -> int {
    std::printf("ok:          %d\n", capture("COM3", "capture.bin", 99));
    std::printf("kein Geraet: %d\n", capture("COM3", "capture.bin", 0));
    std::printf("Datei:       %d\n", capture("COM3", "gibt/es/nicht/x.bin", 99));
    std::printf("Lesefehler:  %d\n", capture("COM3", "capture.bin", 3));
    std::printf("offen: %d Geraete, %d Dateien\n", g_open_devices, g_open_files);
}
```

Ausgabe:

```text
ok:          0
kein Geraet: -1
Datei:       -2
Lesefehler:  -3
offen: 0 Geraete, 0 Dateien
```

**Was an der Lösung zu besprechen ist:**

- `capture` enthält keine einzige Freigabe mehr. Vier Ausgänge, null
  Cleanup-Zeilen.
- `out` ist nach `dev` deklariert und wird deshalb zuerst geschlossen. Hier
  ist die Reihenfolge egal; bei einer Datei, die über das Gerät geschrieben
  wird, wäre sie es nicht. Die Sprache sorgt dafür, dass sie stimmt, wenn die
  Deklarationsreihenfolge die Abhängigkeit abbildet.
- `static_assert(sizeof(DevicePtr) == sizeof(Device*))` beweist zur
  Übersetzungszeit, dass der Deleter keinen Platz kostet. Das ist eine gute
  Gelegenheit, `static_assert` (C++11) im Vorbeigehen einzuführen; im Detail
  kommt es in Baustein 06.
- Der Rückgabewert von `fwrite` wird ignoriert, in `start` wie in der
  Lösung. Das ist Absicht, um die Übung klein zu halten, und gleichzeitig der
  Aufhänger für den ersten Zusatz.

**Typische Lösungen aus der Gruppe, mit Bewertung:**

- *`std::unique_ptr<Device, decltype(&dev_close)>`:* funktioniert, ist aber
  doppelt so groß und braucht `dev_close` bei jeder Konstruktion als
  Argument. Den `static_assert` einbauen lassen, dann sieht man es.
- *Eine eigene Klasse `DeviceGuard` mit Destruktor:* ebenfalls richtig. Darauf
  achten, dass Kopieren verboten ist. Fehlt das, ist es der Fehler aus dem
  Stolperstein „Kopierbare RAII-Klasse“ weiter unten.
- *`unique_ptr`, aber `dev_close(dev.release())` am Ende von `capture`
  behalten:* Das ist die alte Denkweise im neuen Typ. Nachfragen, was die
  Zeile tut, die der Destruktor nicht schon täte.
- *Lambda als Deleter:* `auto del = [](Device* d){ dev_close(d); };` mit
  `std::unique_ptr<Device, decltype(del)>`. Geht, ist aber vor Baustein 07
  nicht das Thema. Vor C++20 ist ein Lambda-Typ außerdem nicht
  default-konstruierbar; man muss `del` bei jeder Konstruktion mitgeben.

### Lösung Zusatz 1: vierter Fehlerausgang

In `start` kommt ein Zweig mit vollständigem Cleanup dazu, also drei bis vier
Zeilen, von denen zwei Freigaben sind, die man richtig abschreiben muss. In
der Lösung eine Zeile:

```cpp
if (std::fwrite(block, 1, static_cast<std::size_t>(n), out.get())
        != static_cast<std::size_t>(n)) return -4;
```

### Lösung Zusatz 2: `int`-Deskriptor

**Warum `unique_ptr` nicht direkt passt:** `unique_ptr<T, D>` verwaltet
einen Wert vom Typ `D::pointer`, wenn der Deleter einen solchen Typ
definiert, sonst `T*`. Dieser Typ muss die Anforderungen *NullablePointer*
erfüllen: Er muss mit `nullptr` vergleichbar und aus `nullptr` konstruierbar
sein. `int` erfüllt das nicht. Ein Versuch mit `using pointer = int;` im
Deleter scheitert mit GCC 13 an einem Vergleich `int != nullptr` tief in
`<memory>` (geprüft). Dazu kommt, dass `0` ein gültiger Deskriptor sein kann
und „ungültig“ `-1` ist, nicht null.

Man könnte einen eigenen Typ schreiben, der `int` einpackt und
*NullablePointer* erfüllt. Das ist mehr Code als die eigene Klasse und für
dieses Seminar zu viel.

```cpp
// Uebung 01, Zusatz: Geraet ueber int-Deskriptor, eigene RAII-Klasse.
#include <cstdio>

static int g_open_devices = 0;
auto dev_open_fd(const char* /*port*/, bool ok) -> int { if (!ok) return -1; ++g_open_devices; return 3; }
auto dev_close_fd(int /*fd*/) -> void { --g_open_devices; }

class DeviceHandle {
public:
    explicit DeviceHandle(int fd) noexcept : fd_{fd} {}
    ~DeviceHandle() { if (fd_ >= 0) dev_close_fd(fd_); }
    DeviceHandle(const DeviceHandle&) = delete;
    auto operator=(const DeviceHandle&) -> DeviceHandle& = delete;
    auto get() const noexcept -> int { return fd_; }
    explicit operator bool() const noexcept { return fd_ >= 0; }
private:
    int fd_;
};

auto open_device(const char* port, bool ok) -> DeviceHandle {
    return DeviceHandle{dev_open_fd(port, ok)};   // ab C++17: garantierte copy elision
}

auto use(bool ok) -> int {
    DeviceHandle dev = open_device("COM3", ok);
    if (!dev) return -1;
    return 0;
}

auto main() -> int {
    std::printf("%d %d\n", use(true), use(false));
    std::printf("offen: %d Geraete\n", g_open_devices);
}
```

Ausgabe:

```text
0 -1
offen: 0 Geraete
```

**Der eigentliche Lerneffekt des Zusatzes**, und der Übergang zu den
Bausteinen 02 und 03: `open_device` gibt `DeviceHandle` per Wert zurück,
obwohl die Klasse weder kopierbar noch verschiebbar ist. Mit `-std=c++17`
kompiliert das, weil ab C++17 bei `return DeviceHandle(...)` die copy elision
garantiert ist. Mit `-std=c++14` scheitert dieselbe Datei an zwei Stellen
mit „use of deleted function“ (geprüft mit GCC 13). Wer eine solche Klasse
vor C++17 zurückgeben will, braucht einen Move-Konstruktor, und genau das
ist Baustein 03. Für die Teilnehmer mit älteren Toolchains ist das eine
Stelle, an der der Standard den Unterschied macht.

Dass das Löschen des Kopierkonstruktors die impliziten Move-Operationen
ebenfalls unterdrückt, ist eine Regel, die viele nicht kennen. Hier kurz
nennen, in Baustein 03 ausführlich.

## Stolpersteine

**Funktionszeiger als Deleter.** `std::unique_ptr<FILE, decltype(&std::fclose)>`
funktioniert, verdoppelt aber die Größe des `unique_ptr` und erschwert das
Inlining. Der Deleter muss außerdem bei jeder Konstruktion mitgegeben
werden. Ein leeres Funktionsobjekt wie `FileCloser` kostet nichts.

#### Für den Trainer

- Zahlen mit GCC 13 auf x86-64 (geprüft): `sizeof` 16 mit Funktionszeiger,
  8 mit `FileCloser`.
- Mit glibc warnt GCC 13 bei `decltype(&std::fclose)` zusätzlich mit
  `-Wignored-attributes`, weil `fclose` dort Attribute trägt, die im
  Template-Argument verloren gehen (geprüft unter Linux). Ob MinGW das auch
  tut, weiß ich nicht. In einem `after/` mit hoher Warnstufe würde es auffallen.
- Seit C++20 ist es nach meinem Kenntnisstand formal nicht mehr erlaubt, die
  Adresse einer Funktion der Standardbibliothek zu nehmen, außer bei
  ausdrücklich als *addressable* bezeichneten Funktionen (P0551). In C++17
  ist das kein Thema, in der Praxis funktioniert es weiterhin. Nur erwähnen,
  wenn jemand den Funktionszeiger verteidigt.

**Der Deleter wird bei `nullptr` nicht aufgerufen.** Das ist gewollt: Ein
gescheitertes `fopen` braucht keine Sonderbehandlung, `if (!f) return false;`
genügt. Wer im Deleter trotzdem auf `nullptr` prüft, schadet nichts, verrät
aber, dass er dem Typ noch nicht traut.

#### Für den Trainer

Der Destruktor von `unique_ptr` ruft den Deleter nur, wenn `get() != nullptr`
(C++11). `reset()` ebenso. Die Prüfung im Deleter ist also nie nötig. Sie zu
verbieten wäre trotzdem falsch: Wer den Deleter auch an anderer Stelle von
Hand aufruft, braucht sie. Es reicht der Hinweis, dass sie für `unique_ptr`
überflüssig ist.

**Fehler beim Freigeben gehen verloren.** `fclose` kann scheitern, beim
Schreiben zum Beispiel, weil der Puffer erst beim Schließen geleert wird. Der
Deleter muss den Rückgabewert verwerfen, denn er darf nicht werfen und kann
nichts zurückgeben. Wo der Fehler beim Schließen zählt, braucht es einen
expliziten Aufruf vor dem Scope-Ende. Der Destruktor bleibt das
Sicherheitsnetz für alle anderen Pfade. Das kommt in Baustein 05 wieder.

#### Für den Trainer

Das Muster für den expliziten Abschluss:

```cpp
auto finish(FilePtr f) -> bool {               // nimmt das Eigentum
    return std::fclose(f.release()) == 0;      // Ergebnis auswerten
}

// im Aufrufer, auf dem Gutpfad:
if (!finish(std::move(out))) return -5;        // std::move: Baustein 03
```

Auf allen Fehlerpfaden schließt weiterhin der Deleter, dort ist der Fehler
beim Schließen ohnehin zweitrangig. Diesen Punkt wird ein erfahrener
C-Entwickler mit hoher Wahrscheinlichkeit bringen, und er hat recht. Die
Antwort ist nicht „RAII löst das“, sondern: RAII übernimmt den Normalfall
und alle Fehlerpfade; für den einen Gutpfad, auf dem das Ergebnis des
Schließens zählt, schließt man explizit. Das ist dieselbe Arbeitsteilung wie
bei `std::fstream::close()`.

`std::move` und `unique_ptr` als Wertparameter greifen hier auf Baustein 03
vor. Wenn die Frage in 01 kommt, zeigen und auf 03 verweisen; nicht erklären.

**`release()` ist nicht `reset()`.** `release()` gibt den Zeiger heraus und
entbindet den `unique_ptr` von der Verantwortung. Wer das Ergebnis nicht
weiterverarbeitet, hat ein Leck. `reset()` gibt frei.

#### Für den Trainer

Merkhilfe für die Gruppe: `release()` heißt „ich *entlasse* dich aus der
Verantwortung“, nicht „ich *gebe frei*“. Der Name ist schlecht gewählt, und
das darf man sagen. Auf eine Warnung kann man sich nicht verlassen: Die
libstdc++ von GCC 13 markiert `release()` nicht als `[[nodiscard]]`
(geprüft), ein verworfenes `p.release();` kompiliert still zum Leck. Bei MSVC
nicht geprüft.

**`get()` herausgeben heißt nicht Eigentum herausgeben.** Ein Zeiger aus
`get()` darf nicht freigegeben und nicht länger gehalten werden als der
`unique_ptr`. Wer ihn in einer Struktur speichert, hat die Frage nach dem
Besitzer wieder offen.

#### Für den Trainer

Das ist der Stolperstein, der im Projektalltag am häufigsten auftritt:
`get()` wird an eine C-API übergeben, die den Zeiger in einer eigenen
Struktur ablegt (Callback-Kontext, Registrierung). Dann lebt der Zeiger
länger als sein Besitzer. Der Compiler hilft hier nicht. GCC hat zwar
`-Wdangling-pointer` (ab GCC 12) und `-Wuse-after-free`, beide fangen nur
einfache lokale Fälle. Das ist ein Aufhänger für Baustein 08.

**Die Deklarationsreihenfolge ist die Freigabereihenfolge.** In b-cleanup
hängt nichts voneinander ab. Hängt eine Ressource von einer anderen ab (eine
Verbindung, die über ein Gerät läuft), muss die abhängige *nach* der
anderen deklariert sein. Dann wird sie zuerst freigegeben.

#### Für den Trainer

Das gilt für lokale Variablen und genauso für Member einer Klasse: Member
werden in umgekehrter Reihenfolge ihrer *Deklaration in der Klasse* zerstört,
unabhängig von der Reihenfolge in der Initialisierungsliste. GCC warnt mit
`-Wreorder` (in `-Wall`), wenn die Initialisierungsliste eine andere
Reihenfolge suggeriert. Das ist die Stelle, an der der Fehler in echten
Projekten passiert, nicht bei lokalen Variablen.

**Namenlose Temporäre.** Bei eigenen RAII-Klassen, vor allem für Sperren:
`Lock{m};` erzeugt ein temporäres Objekt, das am Ende der Anweisung schon
wieder zerstört ist. Die Sperre hält keine einzige Zeile lang. Richtig ist
`Lock guard{m};` oder `Lock guard(m);`: RAII-Objekte bekommen immer einen
Namen.

#### Für den Trainer

Mit runden Klammern ist es noch tückischer. `Lock(m);` ist in C++ keine
Erzeugung eines Temporären, sondern die *Deklaration* einer Variablen `m`
vom Typ `Lock`. Mit GCC 13, `-std=c++17 -Wall -Wextra` geprüft:

```cpp
auto h(std::mutex& m) -> void { Lock{m}; }   // kompiliert, keine Warnung, sperrt nichts
auto k(std::mutex& m) -> void { Lock(m); }   // Fehler: Deklaration von 'Lock m'
                                     // ueberdeckt den Parameter
// in einer Memberfunktion, mtx_ ist Member:
std::unique_lock<std::mutex>(mtx_);  // kompiliert: neue lokale Variable mtx_,
                                     // default-konstruiert, sperrt nichts.
                                     // Nur -Wparentheses warnt.
```

Der gefährliche Fall ist also `Lock{m};` (gar keine Warnung) und
`unique_lock<...>(member);`, weil `unique_lock` einen Default-Konstruktor
hat. `[[nodiscard]]` an der Klasse hilft bei `Lock{m};` mit GCC 13 nicht,
weder mit C++17 noch mit C++20 (geprüft).

**Achtung, Konzeptheft:** Im Abschnitt RAII, Fallstricke, steht
„`Lock(m);` erzeugt ein temporäres Objekt“. Das stimmt so nicht, siehe oben.
Der Satz sollte auf `Lock{m};` umgestellt werden.

**Kopierbare RAII-Klasse.** Wer statt `unique_ptr` eine eigene Klasse mit
Destruktor schreibt und das Kopieren nicht verbietet, bekommt vom Compiler
einen Kopierkonstruktor geschenkt, der das Handle kopiert. Zwei Objekte,
eine Ressource, doppelte Freigabe.

#### Für den Trainer

Das ist die Rule of Three aus dem Konzeptheft (Abschnitt RAII). In 01 genügt
`= delete` für Kopierkonstruktor und Kopierzuweisung (C++11). Vor C++11
machte man sie `private` und ließ sie undefiniert; viele Teilnehmer kennen
das noch und erkennen es wieder. Move kommt in 03.

**Deleter mit Zustand.** Gibt der Deleter einen Puffer an einen Pool zurück
oder braucht er einen Gerätekontext, trägt er Zustand. Dann ist die Frage,
wo er nach einem Move oder einer Umwandlung in `shared_ptr` liegt, nicht
mehr trivial. Für Baustein 01 genügen zustandslose Deleter. Die Details
stehen im Konzeptheft, Abschnitt „Deleter bei Move, Kopie und Umwandlung“,
und gehören zu Baustein 03.

#### Für den Trainer

Wenn die Frage in 01 kommt (bei Teams mit eigenem Pool-Allokator ist das
wahrscheinlich): Ein Deleter mit Zustand macht den `unique_ptr` größer, um
genau diesen Zustand. `unique_ptr<Buffer, PoolDeleter>` mit einem Zeiger auf
den Pool ist zwei Zeiger groß. Das ist kein Overhead, sondern die
Information, die man in C als zweiten Parameter durchreichen würde. Alles
andere auf 03 verschieben.

## Diskussionspunkte

**„Ich weiß doch, wann ich aufräumen muss.“** Wahrscheinlich ja. b-cleanup
zeigt aber nicht den ersten Autor, sondern die Änderung danach: Der neue
Fehlerzweig kopiert den Cleanup und vergisst eine Zeile, und drei von vier
Testfällen sehen korrekt aus. Frage an die Gruppe: Wer testet bei euch den
Pfad, auf dem das zweite Senden scheitert?

#### Für den Trainer

Nicht widersprechen, sondern die Frage verschieben: vom Autor zum Wartenden.
Wenn die Übung schon gelaufen ist, die Zeitnotiz aus Schritt 1 abfragen. Wer
länger als eine Minute gesucht hat, hat das Argument selbst geliefert.

Typische Erwiderung: „Dafür gibt es Code-Reviews.“ Antwort: Ja, und das
Review hat dieselbe Aufgabe wie Schritt 1 der Übung. Mit RAII entfällt sie,
und das Review kann sich um den Inhalt kümmern.

**„Bei uns sind Exceptions verboten.“** In keinem Beispiel dieses Bausteins
wird eine Exception geworfen. Der Destruktor läuft bei `return false`
genauso. RAII ist von Exceptions unabhängig, und das sollte früh gesagt
werden, bevor es als Gegenargument kommt.

#### Für den Trainer

Ergänzend: `-fno-exceptions` (GCC) und das Fehlen von `/EHsc` (MSVC) ändern
an RAII nichts. Mit `-fno-exceptions` lässt sich die Standardbibliothek
weiter benutzen; was sonst werfen würde, endet in einem Abbruch. Ob das im
Projekt zulässig ist, ist eine Frage für Baustein 05. `unique_ptr` mit
eigenem Deleter wirft nie: Der Konstruktor aus einem Zeiger ist `noexcept`,
der Deleter darf laut Anforderung nicht werfen.

**„Bei uns gibt es keine dynamische Allokation.“** `unique_ptr` mit eigenem
Deleter fordert selbst keinen Speicher an. Er verwaltet, was die C-API
liefert. Ein Handle aus einem statischen Pool lässt sich genauso einpacken.
Vorsicht nur bei der Umwandlung in `shared_ptr`: Die legt einen Kontrollblock
auf dem Heap an, ohne dass man es der Zeile ansieht.

#### Für den Trainer

Die Übung ist dafür ein schlechtes Beispiel, weil die Simulation `new`
benutzt. Darauf hinweisen, bevor es jemand anderes tut: Die Simulation
allokiert, `DevicePtr` nicht. In einem echten Gerätetreiber käme `Device*`
aus einem statischen Feld.

`std::make_unique` dagegen allokiert, denn es ruft `new`. In Projekten ohne
Heap ist `unique_ptr` mit eigenem Deleter erlaubt, `make_unique` nicht. Diese
Unterscheidung muss sitzen.

**„Das kostet Performance.“** Nicht behaupten, vorführen: a-file `before` und
`after` mit `-O2` im Compiler Explorer nebeneinander. Mit zustandslosem
Deleter ist `sizeof(FilePtr) == sizeof(FILE*)`, und der erzeugte Code für den
Gutpfad ist gleich. Auch lokal prüfbar mit dem Preset `mingw-release`.

#### Für den Trainer

Vor dem Seminar selbst einmal im Compiler Explorer machen und den Link
vorbereiten. Vorsicht: `before` und `after` sind nicht bitgleich, weil
`before` auf zwei Pfaden das `close()` *nicht* aufruft. Der faire Vergleich
ist `after` gegen eine *korrigierte* `before`-Fassung. Wer `before`
unkorrigiert danebenlegt, bekommt den Einwand „der alte Code ist ja kürzer“
und hat ihn verdient.

Der `static_assert` aus der Übungslösung ist das schnellere Argument für die
Größe: Er beweist es bei jedem Build.

**„Wir haben Millionen Zeilen Altcode.“** Die `using`-Zeile für `FilePtr`
oder `ConnPtr` ändert an der bestehenden C-API nichts. Der Bestand bleibt,
neuer Code dagegen wird sicher. Frage an die Gruppe: Welche drei
`open`/`close`-Paare kommen in euren Projekten am häufigsten vor?

#### Für den Trainer

Die Antworten auf diese Frage notieren. Sie sind das Material für eine
Übung am Nachmittag oder am nächsten Tag: Die Gruppe schreibt für ihre drei
häufigsten Paare je einen Deleter, und die Ergebnisse gehen als Header ins
Projekt. Damit verlässt jemand den ersten Tag mit etwas, das er am Montag
benutzen kann.

**`unique_ptr` mit Deleter oder eigene Klasse?** Ehrlich beantworten: Für
Zeiger-Handles ist `unique_ptr` kürzer. Für Nicht-Zeiger-Handles (`int`-
Deskriptor, Windows-`HANDLE` mit `INVALID_HANDLE_VALUE`) ist eine eigene
Klasse meist klarer. Teilweise Geschmackssache, und das darf man sagen.

#### Für den Trainer

Windows-`HANDLE` ist ein Sonderfall, den Teilnehmer gern bringen: Es ist ein
Zeigertyp (`void*`), aber manche APIs melden Fehler mit `nullptr`, andere mit
`INVALID_HANDLE_VALUE` (`(HANDLE)-1`). `CreateFile` liefert
`INVALID_HANDLE_VALUE`, und `unique_ptr` hält diesen Wert für gültig und ruft
im Destruktor `CloseHandle` darauf auf. Das ist ein echter Fehler, keine
Stilfrage. Abhilfe: eine eigene Klasse, oder eine Factory, die
`INVALID_HANDLE_VALUE` vor dem Einpacken auf `nullptr` abbildet.

**Warum nicht `shared_ptr`, der kann doch alles?** Kurz ansprechen, nicht
ausdiskutieren. Die Gegenfrage reicht: *Wer außer dieser einen Funktion
besitzt die Datei noch?* In beiden Beispielen ist die Antwort „niemand“. Die
ausführlichen Argumente stehen im Konzeptheft und gehören in eine eigene
Runde.

#### Für den Trainer

Die zweite Gegenfrage aus dem shared_ptr-Leitfaden passt hier besonders gut:
*Was passiert, wenn dieses Objekt zu spät stirbt?* Bei einer Datei, die zum
Schreiben offen ist, oder einem Gerät: einiges. Das Argument trägt bei den
hardwarenahen Teams mehr als jede Kostenrechnung.

**Die Abschlussfrage für den Baustein:** Nimm eine Funktion aus deinem
Projekt, die mehr als eine Ressource beschafft. An wie vielen Stellen wird
jede davon freigegeben, und steht an allen Stellen dasselbe?

#### Für den Trainer

Als Hausaufgabe über Nacht geben, nicht im Seminar lösen lassen. Am nächsten
Morgen zwei, drei Funde erzählen lassen. Erfahrungsgemäß findet jemand eine
Stelle, an der nicht überall dasselbe steht, und das ist der beste Einstieg
in Tag 2, den man haben kann. Darauf achten, dass niemand Code aus dem
Kundenprojekt vor der Gruppe zeigen muss, wenn er das nicht will.
