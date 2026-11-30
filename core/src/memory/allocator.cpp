#include "memory/allocator.hpp"

#include <cstring>
#include <utility>

namespace Flock {
  void *sys_alloc(usize size) {
    return malloc(size);
  }

  void *sys_realloc(void *allocation, usize size) {
    return ::realloc(allocation, size);
  }

  void sys_release(void *allocation) {
    ::free(allocation);
  }

  namespace {
    struct AllocatorNode {
      Allocator *    allocator = nullptr;
      AllocatorNode *next      = nullptr;
    };
  }

  static AllocatorNode *base = nullptr;

  void Allocator::push_global(Allocator *allocator) {
    void *ptr = sys_alloc(sizeof(AllocatorNode));
    ASSERT(ptr, "Allocation failed");

    auto *node      = (AllocatorNode *) ptr;
    node->next      = base;
    node->allocator = allocator;
    base            = node;
  }

  void Allocator::pop_global() {
    if (!base) {
      return;
    }

    AllocatorNode *next = base->next;
    sys_release(base);
    base = next;
  }

  Allocator *Allocator::get_global() {
    if (!base) {
      return nullptr;
    }

    return base->allocator;
  }

  void *alloc(Allocator *allocator, usize size, usize align) {
    if (!allocator) {
      return sys_alloc(size);
    }

    return allocator->alloc(size, align);
  }

  void *realloc(Allocator *allocator, void *src, usize src_size, usize dest_size, usize align) {
    if (!allocator) {
      return sys_realloc(src, dest_size);
    }

    return allocator->realloc(src, src_size, dest_size, align);
  }

  void *realloc_to(
    Allocator * src_allocator,
    Allocator * dest_allocator,
    void *      src,
    const usize src_size,
    const usize dest_size,
    const usize align
  ) {
    if (src_allocator == dest_allocator) {
      return src;
    }

    void *dest = alloc(dest_allocator, dest_size, align);
    if (!dest) {
      return nullptr;
    }

    memcpy(dest, src, src_size < dest_size ? src_size : dest_size);
    release(src_allocator, src, src_size);
    return dest;
  }

  void release(Allocator *allocator, void *ptr, usize size) {
    if (!allocator) {
      return sys_release(ptr);
    }

    return allocator->release(ptr, size);
  }

  Maybe<BumpAllocator> BumpAllocator::make(const usize size) {
    void *allocation = Flock::alloc(get_global(), size);
    if (!allocation) {
      return {};
    }

    BumpAllocator allocator = {};
    allocator.base_         = get_global();
    allocator.ptr_          = (byte *) allocation;
    allocator.size_         = size;
    allocator.offset_       = 0;

    return allocator;
  }

  BumpAllocator::BumpAllocator(BumpAllocator &&other) noexcept {
    ptr_    = other.ptr_;
    size_   = other.size_;
    offset_ = other.offset_;

    other.ptr_    = nullptr;
    other.size_   = 0;
    other.offset_ = 0;
  }

  BumpAllocator &BumpAllocator::operator=(BumpAllocator &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    if (ptr_) {
      Flock::release(base_, ptr_, size_);
    }

    ptr_    = other.ptr_;
    size_   = other.size_;
    offset_ = other.offset_;

    other.ptr_    = nullptr;
    other.size_   = 0;
    other.offset_ = 0;

    return *this;
  }

  BumpAllocator::~BumpAllocator() {
    if (ptr_) {
      Flock::release(base_, ptr_, size_);
    }
    if (get_global() == this) {
      pop_global();
    }
  }

  void *BumpAllocator::alloc(usize size, usize align) {
    usize allocation_offset = align - (usize) (ptr_ + offset_) % align;
    allocation_offset       = allocation_offset == align ? 0 : allocation_offset;

    if (size_ < offset_ + allocation_offset + size) {
      return nullptr;
    }

    void *ptr = ptr_ + offset_ + allocation_offset;
    offset_   += allocation_offset + size;

    return ptr;
  }

  void *BumpAllocator::realloc(void *src, usize src_size, usize dest_size, usize align) {
    void *dest = alloc(dest_size, align);
    if (!dest) {
      return nullptr;
    }

    const usize min_size = src_size < dest_size ? src_size : dest_size;
    memcpy(dest, src, min_size);

    return dest;
  }

  void BumpAllocator::release(void *, usize) {
    // No-op
  }

  void BumpAllocator::reset() {
    offset_ = 0;
  }

  void BumpAllocator::set_global() {
    push_global(this);
  }
}
