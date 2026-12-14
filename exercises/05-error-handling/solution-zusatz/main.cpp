// solution-zusatz: Dieselben RAII-Klassen, Fehler als Exceptions. Der Rumpf
// von save_records enthaelt nur noch den Gutfall.
#include "flash.hpp"
#include <stdexcept>
#include <utility>

class BusLock {
public:
    BusLock() { flash::bus_lock(); }
    ~BusLock() { flash::bus_unlock(); }
    BusLock(const BusLock&) = delete;
    auto operator=(const BusLock&) -> BusLock& = delete;
};

class FlashTransaction {
public:
    explicit FlashTransaction(int slot) : h_{flash::begin(slot)} {
        if (h_ < 0) throw std::runtime_error("Slot belegt");
    }
    ~FlashTransaction() { if (h_ >= 0) flash::abort(h_); }
    FlashTransaction(const FlashTransaction&) = delete;
    auto operator=(const FlashTransaction&) -> FlashTransaction& = delete;

    auto write(const flash::Record& r) -> void {
        if (flash::write(h_, r) < 0) throw std::runtime_error("Datensatz ungueltig");
    }
    auto commit() -> void { flash::commit(std::exchange(h_, -1)); }

private:
    int h_;
};

auto save_records(int slot, const flash::Record* r, int n) -> void {
    BusLock lock;
    FlashTransaction tx{slot};          // wirft: lock wird trotzdem freigegeben
    for (int i = 0; i < n; ++i) tx.write(r[i]);
    tx.commit();
}

auto try_save(int slot, const flash::Record* r, int n) -> void {
    try {
        save_records(slot, r, n);
        std::printf("Slot %d: ok\n", slot);
    } catch (const std::exception& e) {
        std::printf("Slot %d: %s\n", slot, e.what());
    }
}

auto main() -> int {
    const flash::Record good[] = {{1, 10}, {2, 20}, {3, 30}};
    const flash::Record bad[]  = {{1, 10}, {2, -5}, {3, 30}};

    try_save(1, good, 3);
    try_save(2, good, 3);
    try_save(3, bad, 3);
    flash::report();
}
