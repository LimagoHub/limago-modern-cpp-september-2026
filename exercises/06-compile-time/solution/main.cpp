// solution: Dieselbe Konfiguration mit constexpr-Konstanten, constexpr-
// Funktionen und einem enum class. Was zur Compilezeit feststeht, wird zur
// Compilezeit geprueft.
#include <cstdint>
#include <cstdio>

constexpr std::uint32_t f_cpu = 48000000;
constexpr std::uint32_t uart_base = 0x40011000;
constexpr std::uint32_t uart_cr_offset = 0x0C;
constexpr std::uint32_t uart_cr = uart_base + uart_cr_offset;
constexpr std::uint32_t oversample = 2;

constexpr auto baud_div(std::uint32_t clk, std::uint32_t baud) -> std::uint32_t { return clk / baud; }
constexpr auto timeout_cycles(std::uint32_t ms) -> std::uint32_t { return ms * (f_cpu / 1000); }

enum class Parity { none, even, odd };           // C++11

constexpr std::uint32_t div_115200 = baud_div(f_cpu, 115200 * oversample);
static_assert(div_115200 > 0 && div_115200 <= 0xFFFF, "Teiler passt nicht ins 16-Bit-Register");
static_assert(uart_cr % 4 == 0, "Register muessen wortausgerichtet sein");

auto configure(std::uint32_t cr_word, std::uint32_t div, std::uint32_t timeout, Parity parity) -> void {
    std::printf("  CR-Wort:    0x%08X\n", static_cast<unsigned>(cr_word));
    std::printf("  Teiler:     %u\n", static_cast<unsigned>(div));
    std::printf("  Timeout:    %u Takte\n", static_cast<unsigned>(timeout));
    std::printf("  Paritaet:   %d\n", static_cast<int>(parity));
}

auto main() -> int {
    const std::uint32_t fast = 1;
    std::printf("Konfiguration:\n");
    configure(uart_cr / 4,
              div_115200,
              timeout_cycles(fast + 9),
              Parity::even);
    // configure(uart_cr / 4, div_115200, timeout_cycles(10), 3);   // Fehler: int ist keine Parity
}
