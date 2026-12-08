// before: Ein Frame merkt sich nur die Adresse der Daten. Alle Frames in der
// Warteschlange zeigen in denselben Empfangspuffer.
#include <cstddef>
#include <cstdio>

static char rx_buf[32];   // Empfangspuffer des Treibers, wird wiederverwendet

// Simuliert den Empfang: schreibt Nachricht Nummer msg in rx_buf.
std::size_t receive(int msg) {
    return static_cast<std::size_t>(std::snprintf(rx_buf, sizeof rx_buf, "MSG %d", msg));
}

struct Frame { const char* data; std::size_t len; };

int main() {
    Frame queue[3];
    for (int i = 0; i < 3; ++i) {
        std::size_t n = receive(i);
        queue[i] = Frame{rx_buf, n};      // merkt sich nur die Adresse
    }
    for (const Frame& f : queue)
        std::printf("%.*s\n", static_cast<int>(f.len), f.data);
}
