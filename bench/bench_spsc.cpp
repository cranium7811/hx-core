#include <chrono>
#include <cstdint>
#include <iostream>
#include <thread>
#include "./hx/concurrency/spsc_ring.hpp"

using hx::concurrency::SpscRing;

static void pin_this_thread_to_cpu0() {
#if defined(__linux__)
  cpu_set_t s;
  CPU_ZERO(&s);
  CPU_SET(0, &s);
  pthread_setaffinity_np(pthread_self(), sizeof(s), &s);
#endif
}

int main() {
  constexpr std::size_t CAP = 1 << 14;
  constexpr int N = 5'000'000;

  SpscRing<uint64_t> q(CAP);
  std::atomic<bool> start(false);

  std::thread prod([&] {
    pin_this_thread_to_cpu0();
    while (!start.load(std::memory_order_acquire)) {
    }
    for (int i = 0; i < N;) {
      if (q.try_push(static_cast<uint64_t>(i)))
        ++i;
    }
  });

  std::thread cons([&] {
    pin_this_thread_to_cpu0();
    while (!start.load(std::memory_order_acquire)) {
    }
    uint64_t v;
    int count = 0;
    while (count < N) {
      if (q.try_pop(v))
        ++count;
    }
  });

  using c = std::chrono::high_resolution_clock;
  auto t0 = c::now();
  start.store(true, std::memory_order_release);
  prod.join();
  cons.join();
  auto t1 = c::now();

  double secs = std::chrono::duration<double>(t1 - t0).count();
  double mops = (N / secs) / 1e6;
  std::cout << "Transferred " << N << " messages in " << secs << " seconds -> "
            << mops << " M ops/s (push+pop counted as 1) \n";
}