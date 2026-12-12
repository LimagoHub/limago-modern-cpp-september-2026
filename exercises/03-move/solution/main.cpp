// solution: Das Handle ist verschiebbar. Es wandert als Wert durchs
// Programm, der Besitz steht im Typ, und es gibt kein new und kein delete.
#include "device.hpp"
#include <type_traits>
#include <utility>
#include <vector>

class DeviceHandle {
public:
    explicit DeviceHandle(const char* name) : fd_{dev::open(name)} {}
    ~DeviceHandle() { reset(); }

    DeviceHandle(const DeviceHandle&) = delete;             // C++11
    DeviceHandle& operator=(const DeviceHandle&) = delete;

    DeviceHandle(DeviceHandle&& o) noexcept                 // C++11
        : fd_{std::exchange(o.fd_, -1)} {}                  // std::exchange: C++14

    DeviceHandle& operator=(DeviceHandle&& o) noexcept {
        if (this != &o) {
            reset();                                        // eigenen Deskriptor zuerst schliessen
            fd_ = std::exchange(o.fd_, -1);
        }
        return *this;
    }

    int fd() const { return fd_; }
    bool valid() const { return fd_ >= 0; }

    void reset() {
        if (fd_ >= 0) dev::close(std::exchange(fd_, -1));
    }

private:
    int fd_;
};

static_assert(!std::is_copy_constructible<DeviceHandle>::value, "Handle darf nicht kopierbar sein");
static_assert(std::is_nothrow_move_constructible<DeviceHandle>::value, "Move muss noexcept sein");
static_assert(std::is_nothrow_move_assignable<DeviceHandle>::value, "Move-Zuweisung muss noexcept sein");

// Liefert ein leeres Handle, wenn das Geraet nicht antwortet. Kein Leck:
// h schliesst seinen Deskriptor im Destruktor.
DeviceHandle open_checked(const char* name) {
    DeviceHandle h{name};
    if (!dev::ping(h.fd(), name)) {
        std::printf("  %s antwortet nicht\n", name);
        h.reset();
    }
    return h;   // benanntes Objekt: NRVO oder Move, nie Kopie
}

// Der Bus besitzt seine Geraete. Die Signatur sagt es: attach nimmt per Wert.
class Bus {
public:
    void attach(DeviceHandle h) { devices_.push_back(std::move(h)); }
    std::size_t size() const { return devices_.size(); }

private:
    std::vector<DeviceHandle> devices_;   // Rule of Zero: nichts selbst schreiben
};

int main() {
    {
        Bus bus;
        const char* names[] = {"adc0", "xdac0", "adc1"};
        for (const char* name : names) {
            DeviceHandle h = open_checked(name);
            if (h.valid()) bus.attach(std::move(h));
        }
        std::printf("am Bus: %zu Geraete\n", bus.size());

        DeviceHandle spare = open_checked("adc2");
        spare = open_checked("adc3");   // adc2 wird hier geschlossen
    }
    dev::report();
}
