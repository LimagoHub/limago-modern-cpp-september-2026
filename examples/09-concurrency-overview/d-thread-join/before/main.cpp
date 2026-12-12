// before: 1:1 aus einem Java-Beispiel (Runnable, start, join). In Java
// haelt jeder gestartete Thread die JVM am Leben, main darf einfach enden.
// In C++ endet main, die std::thread-Objekte werden zerstoert, und zwei
// davon sind noch nicht eingesammelt: Der Destruktor ruft std::terminate.
#include <chrono>
#include <cstdio>
#include <random>
#include <string>
#include <thread>
#include <utility>

// Statt "implements Runnable": ein Funktionsobjekt.
class Poller {
public:
    explicit Poller(std::string port) : port_{std::move(port)} {}
    void operator()() const {
        std::mt19937 rng{std::random_device{}()};
        std::uniform_int_distribution<int> pause_ms{0, 100};
        for (int i = 0; i < 5; ++i) {
            std::printf("%s: Statusabfrage %d\n", port_.c_str(), i);
            std::this_thread::sleep_for(std::chrono::milliseconds{pause_ms(rng)});
        }
    }
private:
    std::string port_;
};

int main() {
    std::thread t1{Poller{"COM1"}};
    std::thread t2{Poller{"COM2"}};
    t2.join();
    std::thread t3{Poller{"COM3"}};
    std::printf("main: fertig\n");
}   // t1 und t3 sind noch joinable: std::terminate
