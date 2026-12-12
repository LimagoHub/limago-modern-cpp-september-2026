// demo: Dieselbe Funktion mit Exceptions. Der Rumpf enthaelt nur noch den
// Gutfall; aufgeraeumt wird beim Stack Unwinding von denselben Destruktoren
// wie in a-cleanup-cascade/after. Braucht eingeschaltete Exceptions.
#include "raii.hpp"
#include <stdexcept>

int read_block(int addr) {
    BusLock lock;
    Device dev(addr);
    if (!dev.valid()) throw std::runtime_error("Geraet antwortet nicht");

    PoolBuffer buf = take_buffer();
    if (!buf) throw std::runtime_error("kein Puffer frei");

    if (hw::dev_read(dev.fd(), buf.get()) < 0) throw std::runtime_error("Lesefehler");
    if (buf->data[63] == 0) throw std::runtime_error("Pruefsumme falsch");

    int sum = 0;
    for (unsigned char c : buf->data) sum += c;
    return sum;
}

int main() {
    const int addrs[] = {1, 3, 5, 7};
    for (int addr : addrs) {
        try {
            const int sum = read_block(addr);
            std::printf("Adresse %d: sum=%d\n", addr, sum);
        } catch (const std::exception& e) {
            std::printf("Adresse %d: %s\n", addr, e.what());
        }
    }
    hw::report();
}
