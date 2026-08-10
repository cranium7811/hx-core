#pragma once
#include <cstddef>
#include <new>
#include <type_traits>
#include <vector>
#include <cassert>

namespace hx::memory {
template <class T> class ObjectPool {
  static_assert(!std::is_reference_v<T>, "T must not be a reference.");
  static_assert(std::is_nothrow_destructible_v<T>,
                "T destructor must be noexcept for hot paths.");

public:
  explicit ObjectPool(std::size_t capacity)
      : cap_(capacity), free_top_(capacity) {
    slots_.resize(cap_);
    free_stack_.resize(cap_);
    for (std::size_t i = 0; i < cap_; ++i)
      free_stack_[i] = cap_ - 1 - i;
  }

  ObjectPool(const ObjectPool&) = delete;
  ObjectPool& operator=(const ObjectPool&) = delete;

  std::size_t capacity() const noexcept {
    return cap_;
  }
  std::size_t approx_free() const noexcept {
    return free_top_;
  }
  bool empty() const noexcept {
    return free_top_ == 0;
  }
  bool full() const noexcept {
    return free_top_ == cap_;
  }

  template <class... Args> T* acquire(Args&&... args) {
    if (free_top_ == 0)
      return nullptr;
    const std::size_t idx = free_stack_[--free_top_];
    void* p = static_cast<void*>(&slots_[idx].storage);
    T* obj = ::new (p) T(std::forward<Args>(args)...);
    slots_[idx].in_use = true;
    return obj;
  }

  void release(T* obj) noexcept {
    if (!obj)
      return;
    auto* base = reinterpret_cast<char*>(slots_.data());
    auto* cur = reinterpret_cast<char*>(obj);
    const std::size_t idx = (cur - base) / sizeof(Slot);
    assert(idx < cap_ && "Pointer not in pool.");
    obj->~T();
#if defined(HX_POOL_ZERO_ON_FREE)
    std::memset(&slots_[idx].storage, 0, sizeof(Slot::Storage));
#endif
    slots_[idx].in_use = false;
    free_stack_[free_top_++] = idx;
  }

private:
  struct Slot {
    using Storage = std::aligned_storage_t<sizeof(T), alignof(T)>;
    Storage storage;
    bool in_use = false;
  };

  std::size_t cap_;
  std::vector<Slot> slots_;
  std::vector<std::size_t> free_stack_;
  std::size_t free_top_;
};
} // namespace hx::memory
