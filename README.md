# hx-core

Header-only C++20 library of low-level concurrency and memory primitives.

- `hx::concurrency::SpscRing<T>` — lock-free single-producer/single-consumer ring buffer
- `hx::memory::ObjectPool<T>` — fixed-capacity object pool with free-list allocation

## Build

```sh
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Tests and benchmarks are built by default (`HX_ENABLE_TESTS`, `HX_ENABLE_BENCH`).
