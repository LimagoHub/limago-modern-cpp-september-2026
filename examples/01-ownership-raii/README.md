# 01-ownership-raii

## Worum es geht

## Die Denkumstellung

## Beispiele

Jedes Beispiel ist ein eigenständiges Teilprojekt mit `before/` und `after/`
und kann einzeln weitergegeben werden.

### a-file: Datei lesen (`FILE*`)

Pfad: [`a-file/before`](a-file/before/main.cpp), [`a-file/after`](a-file/after/main.cpp)

`read_header` öffnet eine Datei und prüft die Kopfzeile. Im Fehlerpfad
(leere Datei, falscher Kopf) fehlt in `before` das `fclose`. Ein Zähler
zeigt es: nach den vier Aufrufen sind zwei Handles offen. Nichts im Code
sagt, wer für das Schließen zuständig ist.

In `after` hält ein `unique_ptr<FILE, FileCloser>` das Handle. `read_header`
enthält kein `fclose`, der Zähler bleibt bei 0, egal welcher Pfad genommen wird.

```cpp
using FilePtr = std::unique_ptr<FILE, FileCloser>;
FilePtr f = tracked_fopen(path, "r");
if (!f) return false;   // früher Ausstieg ist jetzt sicher
```

Frage im Seminar: Wo steht, wer `fclose` aufruft?

### b-cleanup: Mehrere Ressourcen (`goto`-Kaskade)

Pfad: [`b-cleanup/before`](b-cleanup/before/main.cpp), [`b-cleanup/after`](b-cleanup/after/main.cpp)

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
FilePtr f(std::fopen(path, "r"));
if (!f) return false;
ConnPtr conn(conn_open());
if (conn_send(conn.get(), buf.get(), n, fail) != 0) return false;  // kein Cleanup nötig
```

Frage im Seminar: Welcher `return` räumt nicht alles auf?

## Übung

## Stolpersteine

## Diskussionspunkte
