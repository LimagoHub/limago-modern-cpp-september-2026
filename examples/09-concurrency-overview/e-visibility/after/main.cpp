// after: Was in Java volatile heisst, heisst in C++ std::atomic (C++11).
// C++-volatile ist etwas anderes: Es ist fuer Hardware-Register gedacht und
// synchronisiert nichts. Ausserdem gehoert der Lade-Thread dem Akku und
// wird im Destruktor eingesammelt, statt per detach verloren zu gehen.
#include <atomic>
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

class Battery {
public:
    explicit Battery(std::string name) : name_{std::move(name)} {}
    ~Battery() { if (charger_.joinable()) charger_.join(); }
    Battery(const Battery&) = delete;
    Battery& operator=(const Battery&) = delete;

    int level() const { return level_.load(); }
    void charge() {
        if (charger_.joinable()) charger_.join();        // vorigen Ladevorgang abwarten
        charger_ = std::thread{[this] { charge_impl(); }};
    }
    void print() const {
        std::printf("Battery{name='%s', level=%d}\n", name_.c_str(), level_.load());
    }
private:
    void charge_impl() {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> delay_ms{0, 2000};
        std::this_thread::sleep_for(std::chrono::milliseconds{delay_ms(rng)});
        ++level_;                                        // atomar: Lesen und Schreiben in einem
    }
    std::string name_;
    std::atomic<int> level_{10};
    std::thread charger_;                                // zuletzt: wird zuerst zerstoert
};

int main() {
    Battery battery{"Pufferakku"};
    battery.print();
    battery.charge();
    battery.print();
    while (battery.level() < 11) {}      // aktives Warten; besser: condition_variable (A4)
    battery.print();
}
