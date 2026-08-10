#include <chrono>
#include <iostream>
#include "./hx/memory/object_pool.hpp"

struct Payload {
  uint64_t x, y, z, w;
  Payload(uint64_t a, uint64_t b, uint64_t c, uint64_t d)
      : x(a), y(b), z(c), w(d) {}
};

int main() {
  using hx::memory::ObjectPool;
  constexpr int N = 2'000'000;
  ObjectPool<Payload> pool(1 << 20); // ~1M slots

  auto t0 = std::chrono::high_resolution_clock::now();
  for (int i = 0; i < N; ++i) {
    auto* p = pool.acquire(i, i + 1, i + 2, i + 3);
    if (!p) {
      std::cerr << "Pool exhausted unexpectedly\n";
      return 1;
    }
    pool.release(p);
  }
  auto t1 = std::chrono::high_resolution_clock::now();

  double secs = std::chrono::duration<double>(t1 - t0).count();
  double ops = (N * 2) / secs; // acquire + release counted
  std::cout << "Pool acquire+release: " << ops / 1e6 << " M ops/s\n";
}
