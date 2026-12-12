// before: Ein Ringpuffer fuer beliebige Elemente im C-Stil, ueber void* und
// Elementgroesse. Der Compiler weiss nicht, was drinsteht.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

struct Ring {
    unsigned char* data;
    std::size_t elem_size;
    std::size_t cap;
    std::size_t head;
    std::size_t count;
};

void ring_init(Ring* r, void* storage, std::size_t elem_size, std::size_t cap) {
    r->data = static_cast<unsigned char*>(storage);
    r->elem_size = elem_size; r->cap = cap; r->head = 0; r->count = 0;
}
int ring_push(Ring* r, const void* elem) {
    if (r->count == r->cap) return -1;
    std::size_t pos = (r->head + r->count) % r->cap;
    std::memcpy(r->data + pos * r->elem_size, elem, r->elem_size);
    ++r->count;
    return 0;
}
int ring_pop(Ring* r, void* out) {
    if (r->count == 0) return -1;
    std::memcpy(out, r->data + r->head * r->elem_size, r->elem_size);
    r->head = (r->head + 1) % r->cap;
    --r->count;
    return 0;
}

struct Sample { std::int32_t timestamp; std::int16_t value; };

int main() {
    std::int16_t storage[8];
    Ring raw;
    ring_init(&raw, storage, sizeof(std::int16_t), 8);   // fuer Rohwerte angelegt

    Sample s = {1000, 42};
    ring_push(&raw, &s);                                  // aber ein Sample hineingelegt

    Sample out = {0, 0};
    ring_pop(&raw, &out);                                 // und als Sample gelesen
    std::printf("timestamp=%d value=%d (erwartet 1000 und 42)\n",
                static_cast<int>(out.timestamp), static_cast<int>(out.value));
}
