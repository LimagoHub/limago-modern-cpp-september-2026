// before: Ein Kommando aus dem Empfangspuffer zerlegen, im C-Stil.
// Kopieren, damit eine Null dahinter steht, strtok, Festpuffer fuer Woerter.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

void handle(const char* rx, std::size_t len) {
    char line[32];
    std::memcpy(line, rx, len);
    line[len] = '\0';

    char* verb = std::strtok(line, " ");
    char* name = std::strtok(NULL, " ");
    char* arg = std::strtok(NULL, " ");

    char key[8];   // "laenger wird kein Parametername"
    std::strncpy(key, name, sizeof key - 1);
    key[sizeof key - 1] = '\0';
    const int value = std::atoi(arg);

    if (std::strcmp(verb, "SET") == 0 && std::strcmp(key, "CALIBRATE") == 0)
        std::printf("CALIBRATE = %d\n", value);
    else
        std::printf("unbekannt: %s (erwartet CALIBRATE = 12)\n", key);

    std::printf("Protokoll: '%s' (erwartet 'SET CALIBRATE 12')\n", line);
}

int main() {
    // Der Empfangspuffer enthaelt 16 gueltige Zeichen, dahinter Reste.
    const char rx[] = "SET CALIBRATE 12#3a#";
    handle(rx, 16);
}
