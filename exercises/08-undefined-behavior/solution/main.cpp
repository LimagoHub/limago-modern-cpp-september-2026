// Uebung 08, Loesung: dieselben drei Funktionen ohne undefined behavior.
// Debug- und Release-Build liefern dieselben Werte.
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

// 1. Erst pruefen, ob der Schritt passt, dann addieren: kein Ueberlauf.
class Uptime {
public:
    explicit Uptime(int start_ms) : ms_{start_ms} {}
    auto advance(int step_ms) -> bool {
        if (step_ms < 0 || step_ms > std::numeric_limits<int>::max() - ms_) return false;
        ms_ += step_ms;
        return true;
    }
    auto ms() const -> int { return ms_; }

private:
    int ms_;
};

// 2. Die Bits des Messwerts per memcpy ins Wort, ein Typ fuer den Slot.
static_assert(sizeof(float) == sizeof(std::uint32_t), "float muss 32 Bit haben");

auto encode(std::uint32_t& word, float v) -> std::uint32_t {
    word = 0x5A5A5A5Au;
    std::memcpy(&word, &v, sizeof word);
    return word;
}

struct Config {
    int limit;
};

auto load_config() -> Config { return Config{30}; }   // z. B. aus dem Flash

auto main() -> int {
    Uptime uptime{std::numeric_limits<int>::max() - 100};
    const bool ok = uptime.advance(500);
    std::printf("Zaehler weitergezaehlt: %s, Stand %d (erwartet nein, 2147483547)\n",
                ok ? "ja" : "nein", uptime.ms());

    std::uint32_t slot = 0;
    const std::uint32_t sent = encode(slot, 2.0f);
    std::printf("Telegramm: 0x%08X (erwartet 0x40000000)\n", static_cast<unsigned>(sent));

    // 3. std::max liefert eine Referenz auf eines der Argumente. Als Wert
    //    uebernehmen, dann ist es egal, wie lange die Argumente leben.
    const int limit = std::max(load_config().limit, 25);
    int history[8];
    for (int i = 0; i < 8; ++i) history[i] = i;
    std::printf("Grenzwert: %d (erwartet 30), history[7] = %d\n", limit, history[7]);
}
