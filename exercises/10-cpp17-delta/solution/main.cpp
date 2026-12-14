// Uebung 10, Loesung: dasselbe Protokoll mit C++17. Die Ausgabe ist gleich.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <optional>
#include <type_traits>
#include <utility>

namespace telemetry::proto {

inline constexpr std::uint8_t sync_byte{0xA5};

enum class Kind : std::uint8_t { temperature = 1, voltage = 2, counter = 3 };

struct Header {
    Kind kind;
    std::uint8_t length;
};

auto parse_header(const std::uint8_t* buf, std::size_t size) -> std::optional<Header> {
    if (size < 3 || buf[0] != sync_byte) return std::nullopt;
    if (buf[1] < 1 || buf[1] > 3) return std::nullopt;
    return Header{static_cast<Kind>(buf[1]), buf[2]};
}

template <typename U>
auto put_unsigned(std::uint8_t* out, U value) -> std::size_t {
    for (std::size_t i = 0; i < sizeof(U); ++i)
        out[i] = static_cast<std::uint8_t>(value >> (8 * (sizeof(U) - 1 - i)));
    return sizeof(U);
}

template <typename T>
auto put_be(std::uint8_t* out, T value) -> std::size_t {
    if constexpr (std::is_enum_v<T>)
        return put_unsigned(out, static_cast<std::make_unsigned_t<std::underlying_type_t<T>>>(value));
    else if constexpr (std::is_integral_v<T>)
        return put_unsigned(out, static_cast<std::make_unsigned_t<T>>(value));
    else
        static_assert(sizeof(T) == 0, "put_be: nur Ganzzahlen und Aufzaehlungen");
}

[[nodiscard]] auto payload_size(Kind kind) -> int {
    int bytes{0};
    switch (kind) {
    case Kind::temperature:
    case Kind::voltage:
        bytes += 1;
        [[fallthrough]];
    case Kind::counter:
        bytes += 4;
        break;
    }
    return bytes;
}

class Statistics {
public:
    auto count(Kind kind) -> void {
        std::lock_guard lock{m_};
        ++per_kind_[static_cast<std::size_t>(kind) - 1];
    }
    struct Top {
        Kind kind;
        int count;
    };
    [[nodiscard]] auto most_frequent() const -> Top {
        std::lock_guard lock{m_};
        const auto it = std::max_element(per_kind_.begin(), per_kind_.end());
        return {static_cast<Kind>(it - per_kind_.begin() + 1), *it};
    }
private:
    mutable std::mutex m_;
    std::array<int, 3> per_kind_{};
};

}  // namespace telemetry::proto

auto main() -> int {
    using namespace telemetry::proto;

    const std::array<std::array<std::uint8_t, 3>, 5> received{{
        {{0xA5, 1, 5}}, {{0xA5, 3, 4}}, {{0x00, 1, 5}}, {{0xA5, 3, 4}}, {{0xA5, 9, 1}}}};

    Statistics stats;
    for (std::size_t i = 0; i < received.size(); ++i) {
        if (const auto h = parse_header(received[i].data(), received[i].size())) {
            stats.count(h->kind);
            std::printf("Telegramm %u: Art %d, %d Bytes Nutzdaten\n", static_cast<unsigned>(i),
                        static_cast<int>(h->kind), payload_size(h->kind));
        } else {
            std::printf("Telegramm %u: ungueltig\n", static_cast<unsigned>(i));
        }
    }

    const auto [top_kind, top_count] = stats.most_frequent();
    std::printf("haeufigste Art: %d (%d mal)\n", static_cast<int>(top_kind), top_count);

    std::array<std::uint8_t, 8> reply{};
    std::size_t n{0};
    n += put_be(reply.data() + n, sync_byte);
    n += put_be(reply.data() + n, top_kind);
    n += put_be(reply.data() + n, std::int16_t{-300});
    std::printf("Antwort:");
    for (std::size_t i = 0; i < n; ++i) std::printf(" %02X", reply[i]);
    std::printf("\n");
}
