#include "pool.hpp"
std::shared_ptr<Buffer> make_shared_buffer(BufferPool& pool) {
    PoolDeleter d{&pool};
    std::unique_ptr<Buffer, PoolDeleter&> u(pool.take(), d);
    return std::move(u);   // GCC: -Wredundant-move, s. Stolpersteine
}
int main() { BufferPool x("X"); auto s = make_shared_buffer(x); s.reset(); std::printf("in_use=%d\n", x.in_use()); }
