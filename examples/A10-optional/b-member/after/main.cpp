// A10 after: std::optional<T> (C++17, <optional>) als Platz fuer ein Objekt,
// das es mal gibt und mal nicht. Speicher und Flag liegen im optional, ohne
// Heap. emplace() zerstoert einen vorhandenen Wert, bevor es den neuen
// konstruiert; reset() und der Destruktor zerstoeren ihn. Die Lebensdauer
// steht im Typ, nicht mehr in der Disziplin des Aufrufers.
// emplace() konstruiert in place: SerialPort muss weder kopierbar noch
// verschiebbar sein.
#include <cstdio>
#include <optional>

class SerialPort {
public:
    SerialPort(int port, long baud) : port_(port) {
        std::printf("  COM%d geoeffnet (%ld Baud)\n", port_, baud);
    }
    ~SerialPort() { std::printf("  COM%d geschlossen\n", port_); }
    SerialPort(const SerialPort&) = delete;                       // damit auch nicht movable
    auto operator=(const SerialPort&) -> SerialPort& = delete;
    auto send(const char* msg) -> void { std::printf("  COM%d <- %s\n", port_, msg); }
private:
    int port_;
};

class RadioLink {
public:
    auto connect(int port, long baud) -> void { port_.emplace(port, baud); }
    auto disconnect() -> void { port_.reset(); }
    auto connected() const -> bool { return port_.has_value(); }
    auto send(const char* msg) -> bool {
        if (!port_) return false;
        port_->send(msg);                  // operator-> prueft nicht, daher das if
        return true;
    }
    // Kein Destruktor noetig: ~optional zerstoert den Port, falls vorhanden.

private:
    std::optional<SerialPort> port_;
};

auto main() -> int {
    RadioLink link;
    std::printf("verbinden:\n");
    link.connect(3, 115200);
    link.send("PING");
    std::printf("Baudrate wechseln:\n");
    link.connect(3, 9600);                 // alter Port wird zuerst geschlossen
    link.send("PING");
    std::printf("trennen:\n");
    link.disconnect();
    std::printf("  send: %s\n", link.send("PING") ? "gesendet" : "nicht verbunden");
    std::printf("wieder verbinden:\n");
    link.connect(4, 115200);
    std::printf("sizeof(SerialPort) = %u, sizeof(std::optional<SerialPort>) = %u\n",
                static_cast<unsigned>(sizeof(SerialPort)),
                static_cast<unsigned>(sizeof(std::optional<SerialPort>)));
    std::printf("Ende:\n");
    return 0;
}
