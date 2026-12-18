// 10b demo: Polymorphe Allokatoren (C++17, <memory_resource>).
// Ein std::pmr::vector holt seinen Speicher aus einem Puffer auf dem Stack
// statt vom Heap. Der Typ des Vektors bleibt derselbe, egal woher der
// Speicher kommt.
#include <array>
#include <cstddef>
#include <cstdio>
#include <memory_resource>
#include <new>
#include <numeric>
#include <vector>

// Kennt nur den Vektor, nicht die Herkunft seines Speichers.
auto average(const std::pmr::vector<int>& samples) -> int {
    if (samples.empty()) return 0;
    return std::accumulate(samples.begin(), samples.end(), 0) / static_cast<int>(samples.size());
}

auto main() -> int {
    // 1. Der Speicher: 256 Byte auf dem Stack.
    std::array<std::byte, 256> buffer{};

    // 2. Die Ressource verteilt den Puffer von vorn nach hinten. Ist er voll,
    //    fragt sie ihre upstream-Ressource. null_memory_resource() gibt nie
    //    Speicher heraus, sondern wirft std::bad_alloc: kein stiller Heap.
    std::pmr::monotonic_buffer_resource pool{buffer.data(), buffer.size(),
                                             std::pmr::null_memory_resource()};

    // 3. Der Container bekommt die Ressource als Zeiger mit.
    std::pmr::vector<int> samples{&pool};

    const auto offset = [&buffer](const int* p) {
        return reinterpret_cast<const std::byte*>(p) - buffer.data();
    };

    for (int i = 0; i < 6; ++i) {
        samples.push_back(100 + i);
        std::printf("size %zu, capacity %zu, Daten bei buffer + %td\n",
                    samples.size(), samples.capacity(), offset(samples.data()));
    }

    // 4. Derselbe Typ mit Heap-Speicher: ohne Ressource im Konstruktor nimmt
    //    der Vektor die Standard-Ressource (new/delete).
    std::pmr::vector<int> on_heap{7, 8, 9};

    std::printf("Mittelwert Puffer: %d\n", average(samples));
    std::printf("Mittelwert Heap:   %d\n", average(on_heap));

    // 5. Puffer voll: 100 int = 400 Byte passen nicht in 256 Byte.
    try {
        samples.reserve(100);
    } catch (const std::bad_alloc&) {
        std::printf("reserve(100): std::bad_alloc, Puffer erschoepft\n");
    }

    return 0;
}  // Zerstoerung rueckwaerts: samples, pool, buffer. Die Reihenfolge der
   // Deklaration ist hier Teil der Korrektheit.
