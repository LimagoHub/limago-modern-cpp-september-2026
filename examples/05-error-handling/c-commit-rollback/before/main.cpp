// before: Eine Konfiguration wird Eintrag fuer Eintrag geaendert. Scheitert
// ein Eintrag mittendrin, ist die Konfiguration halb alt, halb neu.
#include <cstdio>

struct Update { int channel; int gain; };

struct GainTable {
    int gain[4];
};

// Liefert false, wenn ein Eintrag ungueltig ist (gain 1..16).
bool apply(GainTable& t, const Update* u, int n) {
    for (int i = 0; i < n; ++i) {
        if (u[i].channel < 0 || u[i].channel > 3) return false;
        if (u[i].gain < 1 || u[i].gain > 16) return false;
        t.gain[u[i].channel] = u[i].gain;
    }
    return true;
}

void print(const GainTable& t) {
    std::printf("  Verstaerkungen: %d %d %d %d\n", t.gain[0], t.gain[1], t.gain[2], t.gain[3]);
}

int main() {
    GainTable table = {{1, 1, 1, 1}};
    const Update batch[] = {{0, 4}, {1, 8}, {2, 32}, {3, 2}};   // 32 ist ungueltig
    const bool ok = apply(table, batch, 4);
    std::printf("apply: %s\n", ok ? "ok" : "abgelehnt");
    print(table);
}
