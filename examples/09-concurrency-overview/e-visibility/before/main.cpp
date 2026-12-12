// before: Ein Hintergrund-Thread laedt einen Akku um eine Stufe, main
// wartet aktiv darauf. level_ ist ein einfaches int, das beide Threads ohne
// Synchronisation benutzen: ein data race, also undefined behavior.
//
// Mit GCC 13.3 (Linux) geprueft:
//   -O0 (mingw-debug):   laeuft durch, am Ende level=11.
//   -O1:                 haengt in der Warteschleife.
//   -O2 (mingw-release): die Warteschleife ist weg, am Ende level=10.
// Ohne Synchronisation darf der Compiler annehmen, dass kein anderer
// Thread level_ aendert. Dann ist die Schleife entweder endlos (-O1), oder
// sie ist eine Endlosschleife ohne Wirkung, und die darf er ganz streichen
// (-O2, Fortschrittsgarantie im Standard).
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

class Battery {
public:
    explicit Battery(std::string name) : name_{std::move(name)} {}
    int level() const { return level_; }
    void charge() {
        std::thread{[this] { charge_impl(); }}.detach();   // starten und vergessen
    }
    void print() const {
        std::printf("Battery{name='%s', level=%d}\n", name_.c_str(), level_);
    }
private:
    void charge_impl() {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> delay_ms{0, 2000};
        std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms(rng)});
        level_ = level_ + 1;
    }
    std::string name_;
    int level_{10};                      // von zwei Threads benutzt, ungeschuetzt
};

int main() {
    Battery battery{"Pufferakku"};
    battery.print();
    battery.charge();
    battery.print();
    while (battery.level() < 11) {}      // aktives Warten
    battery.print();
}
