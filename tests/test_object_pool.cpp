#include <cassert>
#include <iostream>
#include <vector>
#include "./hx/memory/object_pool.hpp"

struct Foo {
  int a, b;
  Foo(int x, int y) : a(x), b(y) {}
};

int main() {
  using hx::memory::ObjectPool;
  {
    ObjectPool<Foo> pool(4);
    assert(pool.capacity() == 4);
    assert(pool.approx_free() == 4);

    Foo* f0 = pool.acquire(1, 2);
    Foo* f1 = pool.acquire(3, 4);
    assert(f0 && f1);
    assert(pool.approx_free() == 2);
    assert(f0->a == 1 && f0->b == 2);
    assert(f1->a == 3 && f1->b == 4);

    pool.release(f0);
    pool.release(f1);
    assert(pool.approx_free() == 4);

    Foo* p[4];
    for (int i = 0; i < 4; ++i) {
      p[i] = pool.acquire(i, i + 1);
      assert(p[i]);
    }
    assert(pool.approx_free() == 0);
    Foo* n = pool.acquire(9, 9);
    assert(n == nullptr);

    for (int i = 0; i < 4; ++i) {
      pool.release(p[i]);
    }
    assert(pool.approx_free() == 4);
  }

  std::cout << "PASSED. \n";
  return 0;
}