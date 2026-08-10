#include <cassert>
#include <cstdint>
#include <iostream>
#include <thread>
#include <vector>
#include "./hx/concurrency/spsc_ring.hpp"

using hx::concurrency::SpscRing;

int main() {
  {
    SpscRing<int> q(8);
    assert(q.capacity() == 8);
    assert(q.empty());

    std::cout << "SIZE: " << q.size() << std::endl;

    for (int i = 0; i < 8; ++i) {
      bool ok = q.try_push(i);
      assert(ok);
    }
    assert(q.full());
    bool should_fail = q.try_push(56);
    assert(!should_fail);

    for (int i = 0; i < 8; ++i) {
      int v = -1;
      bool ok = q.try_pop(v);
      assert(ok);
      assert(v == i);
    }
    assert(q.empty());
  }

  {
    constexpr int N = 1'000'000;
    SpscRing<int> q(1024);
    std::atomic<bool> start{false};
    std::thread prod([&] {
      while (!start.load(std::memory_order_acquire)) {
      }
      for (int i = 0; i < N;) {
        if (q.try_push(i))
          ++i;
      }
    });
    std::thread cons([&] {
      while (!start.load(std::memory_order_acquire)) {
      }
      int expect = 0;
      int v;
      while (expect < N) {
        if (q.try_pop(v)) {
          assert(v == expect);
          ++expect;
        }
      }
    });
    start.store(true, std::memory_order_release);
    prod.join();
    cons.join();
  }

  std::cout << "PASSED. \n";
  return 0;
}
