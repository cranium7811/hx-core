#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

namespace hx::concurrency {
template <class T> class SpscRing {
  static_assert(!std::is_reference_v<T>, "T must not be a reference");

public:
  explicit SpscRing(std::size_t capacity)
      : cap_(normalize_pow2(capacity)), mask_(cap_ - 1), buf_(cap_) {
    head_.store(0, std::memory_order_relaxed);
    tail_.store(0, std::memory_order_relaxed);
  }

  SpscRing(const SpscRing&) = delete;
  SpscRing& operator=(const SpscRing&) = delete;

  std::size_t capacity() const noexcept {
    return cap_;
  }

  std::size_t tail() const noexcept {
    return tail_.load(std::memory_order_acquire);
  }

  std::size_t head() const noexcept {
    return head_.load(std::memory_order_acquire);
  }

  bool empty() const noexcept {
    return size() == 0;
  }

  bool full() const noexcept {
    auto t = tail_.load(std::memory_order_acquire);
    auto h = head_.load(std::memory_order_acquire);
    return (t - h) == cap_;
  }

  std::size_t size() const noexcept {
    auto t = tail_.load(std::memory_order_acquire);
    auto h = head_.load(std::memory_order_acquire);
    return t - h;
  }

  bool try_push(const T& v) noexcept(std::is_nothrow_copy_assignable_v<T>) {
    return emplace_impl(v);
  }

  bool try_push(T&& v) noexcept(std::is_nothrow_move_assignable_v<T>) {
    return emplace_impl(std::move(v));
  }

  bool try_pop(T& out) noexcept(std::is_nothrow_move_assignable_v<T>) {
    const std::size_t h = head_.load(std::memory_order_relaxed);
    const std::size_t t = tail_.load(std::memory_order_acquire);
    if (h == t)
      return false;
    out = std::move(buf_[h & mask_]);
    head_.store(h + 1, std::memory_order_release);
    return true;
  }

private:
  template <class U> bool emplace_impl(U&& v) {
    const std::size_t t = tail_.load(std::memory_order_relaxed);
    const std::size_t h = head_.load(std::memory_order_acquire);
    if ((t - h) == cap_)
      return false;
    buf_[t & mask_] = std::forward<U>(v);
    tail_.store(t + 1, std::memory_order_release);
    return true;
  }

  static std::size_t normalize_pow2(std::size_t n) {
    if (n < 2)
      n = 2;
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    if constexpr (sizeof(std::size_t) == 8) {
      n |= n >> 32;
    }
    n++;
    return n;
  }

  alignas(64) std::atomic<std::size_t> head_{0};
  char pad1_[64 - sizeof(std::atomic<std::size_t>) > 0
                 ? 64 - sizeof(std::atomic<std::size_t>)
                 : 1]{};
  alignas(64) std::atomic<std::size_t> tail_{0};
  char pad2_[64 - sizeof(std::atomic<std::size_t>) > 0
                 ? 64 - sizeof(std::atomic<std::size_t>)
                 : 1]{};

  const std::size_t cap_;
  const std::size_t mask_;
  std::vector<T> buf_;
};
} // namespace hx::concurrency
