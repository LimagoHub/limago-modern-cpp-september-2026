// A10 before: Ein Objekt, das es mal gibt und mal nicht, ohne Heap.
// Eine Funkverbindung haelt einen seriellen Port nur, solange sie verbunden
// ist. Kein new erlaubt, also Speicher im Objekt, placement new und ein Flag.
// Lebensdauer ist hier Disziplin: Wer konstruiert, muss auch zerstoeren.
// alignas ist C++11; in C++98 stand hier eine union mit long double.
#include <cstdio>
#include <new>

class SerialPort {                       // Ressource: nicht kopierbar
public:
    SerialPort(int port, long baud) : port_(port) {
        std::printf("  COM%d geoeffnet (%ld Baud)\n", port_, baud);
    }
    ~SerialPort() { std::printf("  COM%d geschlossen\n", port_); }
    void send(const char* msg) { std::printf("  COM%d <- %s\n", port_, msg); }
private:
    SerialPort(const SerialPort&);       // C++98: privat, nicht definiert
    SerialPort& operator=(const SerialPort&);
    int port_;
};

class RadioLink {
public:
    RadioLink() : connected_(false) {}
    ~RadioLink() { disconnect(); }

    void connect(int port, long baud) {
        // Fehler: Ein bestehender Port wird nicht zerstoert, sein
        // Destruktor laeuft nie. Der Compiler sagt nichts.
        new (storage_) SerialPort(port, baud);
        connected_ = true;
    }
    void disconnect() {
        if (connected_) port()->~SerialPort();   // expliziter Destruktoraufruf
        connected_ = false;
    }
    // Nur aufrufen, wenn connected_ true ist.
    void send(const char* msg) { if (connected_) port()->send(msg); }

private:
    SerialPort* port() { return reinterpret_cast<SerialPort*>(storage_); }
    alignas(SerialPort) unsigned char storage_[sizeof(SerialPort)];
    bool connected_;
};

int main() {
    RadioLink link;
    std::printf("verbinden:\n");
    link.connect(3, 115200);
    link.send("PING");
    std::printf("Baudrate wechseln:\n");
    link.connect(3, 9600);               // COM3 wird nie geschlossen
    link.send("PING");
    std::printf("Ende:\n");
    return 0;
}
