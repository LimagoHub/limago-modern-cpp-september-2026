#include "pool.hpp"
auto make_shared_buffer(BufferPool& pool) -> std::shared_ptr<Buffer> {
    PoolBuffer u{pool.take(), PoolDeleter{&pool}};   // Deleter als Wert
    return u;   // implizites Move in den shared_ptr (seit CWG 1579)
}
auto main() -> int { BufferPool x{"X"}; auto s = make_shared_buffer(x); s.reset(); std::printf("in_use=%d\n", x.in_use()); }
