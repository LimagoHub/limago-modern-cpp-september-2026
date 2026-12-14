#include "pool.hpp"
// Variante 1: genau ein Pool im System -> Deleter ohne Zustand
BufferPool g_pool{"G"};
struct GlobalPoolDeleter {
    auto operator()(Buffer* b) const -> void { g_pool.give_back(b); }
};
using GBuffer = std::unique_ptr<Buffer, GlobalPoolDeleter>;
static_assert(sizeof(GBuffer) == sizeof(Buffer*), "ohne Zustand: so gross wie ein Zeiger");
static_assert(sizeof(PoolBuffer) == 2 * sizeof(Buffer*), "mit Zustand: zwei Zeiger");

auto pool_of(const std::shared_ptr<Buffer>& s) -> BufferPool* {
    const PoolDeleter* d = std::get_deleter<PoolDeleter>(s);
    return d ? d->pool : nullptr;
}
auto main() -> int {
    { GBuffer g(g_pool.take()); std::printf("in_use G = %d\n", g_pool.in_use()); }
    std::printf("in_use G = %d\n", g_pool.in_use());
    BufferPool x{"X"};
    std::shared_ptr<Buffer> s = acquire(x);
    std::printf("pool_of(s) == &x: %d\n", pool_of(s) == &x);
    std::shared_ptr<Buffer> m = std::make_shared<Buffer>();
    std::printf("pool_of(make_shared) == nullptr: %d\n", pool_of(m) == nullptr);
    // leerer unique_ptr
    PoolBuffer leer = acquire(x); leer.reset();
    std::shared_ptr<Buffer> e = std::move(leer);
    std::printf("leer: use_count=%ld, pool_of=%p\n", e.use_count(), (void*)pool_of(e));
}
