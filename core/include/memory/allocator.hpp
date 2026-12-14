#pragma once

#include "common.hpp"
#include "maybe.hpp"

namespace Flock {
  void *sys_alloc(usize size);
  void *sys_realloc(void *allocation, usize size);
  void  sys_release(void *allocation);

  class FLK_API Allocator {
  public:
    static void       push_global(Allocator *allocator);
    static void       pop_global();
    static Allocator *get_global();

    virtual ~Allocator() = default;

    virtual void *alloc(usize size, usize align)                                   = 0;
    virtual void *realloc(void *src, usize src_size, usize dest_size, usize align) = 0;
    virtual void  release(void *ptr, usize size)                                   = 0;
    virtual void  reset()                                                          = 0;
  };

  FLK_API void *alloc(Allocator *allocator, usize size, usize align = alignof(usize));
  FLK_API void *realloc(Allocator *allocator, void *src, usize src_size, usize dest_size, usize align = alignof(usize));
  FLK_API void *realloc_to(Allocator *src_allocator, Allocator *dest_allocator, void *src, usize src_size,
                           usize dest_size, usize align = alignof(usize));

  FLK_API void release(Allocator *allocator, void *ptr, usize size);

  class FLK_API BumpAllocator : public Allocator {
    Allocator *base_   = nullptr;
    byte      *ptr_    = nullptr;
    usize      size_   = 0;
    usize      offset_ = 0;

  public:
    static Maybe<BumpAllocator> make(usize size);

    BumpAllocator(const BumpAllocator &other) = delete;
    BumpAllocator(BumpAllocator &&other) noexcept;

    BumpAllocator &operator=(const BumpAllocator &other) = delete;
    BumpAllocator &operator=(BumpAllocator &&other) noexcept;

    ~BumpAllocator() override;

    void *alloc(usize size, usize align) override;
    void *realloc(void *src, usize src_size, usize dest_size, usize align) override;
    void  release(void *ptr, usize size) override;
    void  reset() override;

    void set_global();

  private:
    BumpAllocator() = default;
  };
} // namespace Flock
