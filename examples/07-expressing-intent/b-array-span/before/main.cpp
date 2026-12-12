// before: Ein Empfangspuffer als C-Array, Funktionen mit Zeiger plus Laenge.
// Zweimal geht die Laenge unterwegs verloren, keiner der Fehler stuerzt ab.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

const std::size_t FRAME_MAX = 32;
const std::size_t HEADER = 4;   // Frame: 4 Byte Kopf, Nutzdaten, 1 Byte Pruefsumme

// Die 32 in der Klammer ist Dekoration: frame ist ein Zeiger.
void clear_frame(std::uint8_t frame[FRAME_MAX]) {
    std::memset(frame, 0, sizeof(frame));
}

std::size_t receive(std::uint8_t* frame) {
    const std::uint8_t wire[] = {0xA5, 0x01, 0x00, 0x04, 10, 20, 30, 40, 100};
    std::memcpy(frame, wire, sizeof wire);
    return sizeof wire;
}

std::uint8_t sum8(const std::uint8_t* p, std::size_t n) {
    unsigned s = 0;
    for (std::size_t i = 0; i < n; ++i) s += p[i];
    return static_cast<std::uint8_t>(s);
}

bool checksum_ok(const std::uint8_t* frame, std::size_t len) {
    const std::uint8_t expected = frame[len - 1];
    return sum8(frame + HEADER, len - 1) == expected;   // Kopf nicht abgezogen
}

int main() {
    std::uint8_t frame[FRAME_MAX];
    std::memset(frame, 0x77, sizeof frame);   // Reste des vorigen Frames

    clear_frame(frame);
    std::printf("nach clear_frame: Byte 12 = 0x%02X (erwartet 0x00)\n", frame[12]);

    const std::size_t len = receive(frame);
    std::printf("Pruefsumme: %s (erwartet gueltig)\n",
                checksum_ok(frame, len) ? "gueltig" : "falsch");
}
