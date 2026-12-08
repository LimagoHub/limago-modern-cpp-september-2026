// before: Ergebnis per Out-Parameter. compute_stats verlaesst sich darauf,
// dass der Aufrufer *out vorher richtig vorbelegt hat. Das steht nirgends.
#include <cstdint>
#include <cstdio>

struct Stats { int min; int max; long sum; int count; };

void compute_stats(const std::int16_t* samples, int n, Stats* out) {
    for (int i = 0; i < n; ++i) {
        if (samples[i] < out->min) out->min = samples[i];
        if (samples[i] > out->max) out->max = samples[i];
        out->sum += samples[i];
        ++out->count;
    }
}

int main() {
    const std::int16_t block1[] = {12, 15, 11, 14};
    const std::int16_t block2[] = {20, 22, 21, 23};

    Stats s = {32767, -32768, 0, 0};
    compute_stats(block1, 4, &s);
    std::printf("Block 1: min=%d max=%d mittel=%ld\n", s.min, s.max, s.sum / s.count);

    compute_stats(block2, 4, &s);   // s wird wiederverwendet
    std::printf("Block 2: min=%d max=%d mittel=%ld\n", s.min, s.max, s.sum / s.count);
}
