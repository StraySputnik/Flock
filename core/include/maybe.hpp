#pragma once

#include "common.hpp"

namespace Flock {
  template<typename T>
  class Maybe {
    union Storage {
      char dummy;
      T    value;

      Storage() : dummy() {}

      ~Storage() {}
    };

    Storage storage_;
    bool    has_value_ = false;

    template<typename... Args>
    void construct(Args &&...args) {
      ::new (static_cast<void *>(std::addressof(storage_.value))) T(std::forward<Args>(args)...);
      has_value_ = true;
    }

  public:
    Maybe() = default;
    Maybe(const T &value) { construct(value); }
    Maybe(T &&value) { construct(std::move(value)); }

    Maybe(const Maybe &other) {
      if (other.has_value_)
        construct(other.storage_.value);
    }

    Maybe(Maybe &&other) noexcept(std::is_nothrow_move_constructible_v<T>) {
      if (other.has_value_)
        construct(std::move(other.storage_.value));
    }

    ~Maybe() { reset(); }

    Maybe &operator=(const Maybe &other) {
      if (this == &other)
        return *this;
      if (other.has_value_) {
        if (has_value_)
          storage_.value = other.storage_.value;
        else
          construct(other.storage_.value);
      } else {
        reset();
      }

      return *this;
    }

    Maybe &operator=(Maybe &&other) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                             std::is_nothrow_move_assignable_v<T>) {
      if (this == &other) {
        return *this;
      }

      if (other.has_value_) {
        if (has_value_) {
          storage_.value = std::move(other.storage_.value);
        } else {
          construct(std::move(other.storage_.value));
        }
      } else {
        reset();
      }

      return *this;
    }

    template<typename... Args>
    T &emplace(Args &&...args) {
      reset();
      construct(std::forward<Args>(args)...);
      return storage_.value;
    }

    void reset() {
      if (has_value_) {
        has_value_ = false;
        storage_.value.~T();
      }
    }

    bool     has_value() const { return has_value_; }
    bool     is_empty() const { return !has_value_; }
    explicit operator bool() const { return has_value_; }

    T &get() {
      ASSERT(has_value_, "Get on empty Maybe");
      return storage_.value;
    }

    const T &get() const {
      ASSERT(has_value_, "Get on empty Maybe");
      return storage_.value;
    }

    T &&move() {
      ASSERT(has_value_, "Move on empty Maybe");
      return std::move(storage_.value);
    }

    T &get_or(T &fallback) { return has_value_ ? storage_.value : fallback; }

    const T &get_or(const T &fallback) const { return has_value_ ? storage_.value : fallback; }

    T get_or_default() const { return has_value_ ? storage_.value : T{}; }

    T       *operator->() { return &get(); }
    const T *operator->() const { return &get(); }
    T       &operator*() { return get(); }
    const T &operator*() const { return get(); }
  };
} // namespace Flock
