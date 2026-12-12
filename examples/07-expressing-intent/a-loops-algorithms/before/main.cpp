// before: Messwerte auswerten mit Indexschleifen. Jede Schleife muss man
// lesen, um zu erfahren, was sie tut, und eine davon tut es nicht.
#include <cstdint>
#include <cstdio>

const std::int16_t DROPOUT = -32768;   // Sensor hat keinen Wert geliefert
const std::int16_t SATURATED = 4095;   // ADC am Anschlag

// Entfernt Aussetzer, gibt die neue Anzahl zurueck.
int remove_dropouts(std::int16_t* s, int n) {
    for (int i = 0; i < n; ++i) {
        if (s[i] == DROPOUT) {
            for (int j = i; j < n - 1; ++j)
                s[j] = s[j + 1];
            --n;
        }
    }
    return n;
}

int count_above(const std::int16_t* s, int n, std::int16_t limit) {
    int c = 0;
    for (int i = 0; i < n; ++i)
        if (s[i] > limit) ++c;
    return c;
}

std::int16_t minimum(const std::int16_t* s, int n) {
    std::int16_t m = s[0];
    for (int i = 1; i < n; ++i)
        if (s[i] < m) m = s[i];
    return m;
}

int first_saturated(const std::int16_t* s, int n) {
    for (int i = 0; i < n; ++i)
        if (s[i] == SATURATED) return i;
    return -1;
}

int main() {
    std::int16_t samples[10] = {120, DROPOUT, DROPOUT, 340, 4095,
                                200, DROPOUT, 3900, 4095, 90};
    int n = remove_dropouts(samples, 10);

    std::printf("gueltige Werte:   %d (erwartet 7)\n", n);
    std::printf("ueber 3000:       %d (erwartet 3)\n", count_above(samples, n, 3000));
    std::printf("Minimum:          %d (erwartet 90)\n", minimum(samples, n));
    std::printf("erste Saettigung: Index %d (erwartet 2)\n", first_saturated(samples, n));
}
