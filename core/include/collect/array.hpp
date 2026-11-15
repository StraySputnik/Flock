#pragma once

#include "common.hpp"
#include "maybe.hpp"

namespace Flock {
  template<typename T, usize N>
  class Array {
    T array_[N] = {};

  public:
    static constexpr usize LEN  = N;
    static constexpr usize SIZE = N * sizeof(T);

    Array() = default;

    Array(const Array &other) {
      static_assert(std::is_copy_constructible_v<T>, "T must be copy-constructible");
      for (usize i = 0; i < N; i++) {
        new(array_ + i) T(other.array_[i]);
      }
    }

    Array(Array &&other) noexcept {
      for (usize i = 0; i < N; i++) {
        new(array_ + i) T(std::move(other.array_[i]));
      }
    }

    Array &operator=(const Array &other) {
      if (this == &other) {
        return *this;
      }

      static_assert(std::is_copy_assignable_v<T>, "T must be copy-assignable");
      for (usize i = 0; i < N; i++) {
        array_[i] = other.array_[i];
      }

      return *this;
    }

    Array &operator=(Array &&other) noexcept {
      if (this == &other) {
        return *this;
      }

      static_assert(std::is_copy_assignable_v<T>, "T must be copy-assignable");
      for (usize i = 0; i < N; i++) {
        array_[i] = std::move(other.array_[i]);
      }

      return *this;
    }

    void release() {
      for (usize i = 0; i < N; i++) {
        array_[i].~T();
      }
    }

    [[nodiscard]] constexpr usize len() const {
      return LEN;
    }

    [[nodiscard]] constexpr usize size() const {
      return SIZE;
    }

    [[nodiscard]] const T *ptr() const {
      return array_;
    }

    [[nodiscard]] T *ptr() {
      return array_;
    }

    T &first() {
      return array_[0];
    }

    const T &first() const {
      return array_[0];
    }

    T &last() {
      return array_[N - 1];
    }

    const T &last() const {
      return array_[N - 1];
    }

    T *get(usize idx) {
      if (idx >= N) {
        return nullptr;
      }

      return array_ + idx;
    }

    const T *get(usize idx) const {
      if (idx >= N) {
        return nullptr;
      }

      return array_ + idx;
    }

    T &operator[](usize idx) {
      ASSERT(idx < N, "Out of bounds access");
      return array_[idx];
    }

    const T &operator[](usize idx) const {
      ASSERT(idx < N, "Out of bounds access");
      return array_[idx];
    }

    bool contains(const T &value) const {
      for (usize i = 0; i < N; i++) {
        if (array_[i] == value) {
          return true;
        }
      }

      return false;
    }

    void clear() {
      for (usize i = 0; i < N; i++) {
        array_[i].~T();
      }
    }

    void swap(usize a, usize b) {
      ASSERT(a < N && b < N, "Out of bounds access");
      auto temp = std::move(array_[a]);
      array_[a] = std::move(array_[b]);
      array_[b] = std::move(temp);
    }

    void reverse() {
      for (usize i = 0; i < N / 2; i++) {
        swap(i, N - i - 1);
      }
    }

    void sort() {
      // TODO: Implement sorting
      PANIC();
    }

    void fill(const T &value) {
      for (usize i = 0; i < N; i++) {
        array_[i] = value;
      }
    }

    Maybe<usize> rfindn(const T &value, usize n) const {
      for (usize i = N - 1; i != static_cast<usize>(0) - 1; i--) {
        if (array_[i] == value && n != 0) {
          n--;
        }

        if (array_[i] == value && n == 0) {
          return i;
        }
      }

      return {};
    }

    Maybe<usize> findn(const T &value, usize n) const {
      for (usize i = 0; i < N; i++) {
        if (array_[i] == value && n != 0) {
          n--;
        }

        if (array_[i] == value && n == 0) {
          return i;
        }
      }

      return {};
    }

    Maybe<usize> find(const T &value) const {
      return findn(value, 0);
    }

    Maybe<usize> rfind(const T &value) const {
      return rfindn(value, 0);
    }

    void replacen(const T &value, const T &replace, usize n) {
      while (n != 0) {
        auto i = find(value);
        if (!i) {
          break;
        }

        array_[i.get()] = replace;
        n--;
      }
    }

    void rreplacen(const T &value, const T &replace, usize n) {
      while (n != 0) {
        auto i = find(value);
        if (!i) {
          break;
        }

        array_[i.get()] = replace;
        n--;
      }
    }

    void replace(const T &value, const T &replace) {
      return replacen(value, replace, 1);
    }

    void rreplace(const T &value, const T &replace) {
      return rreplacen(value, replace, 1);
    }

    void replace_all(const T &value, const T &replace) {
      auto  i = findn(value, 0);
      usize n = 1;
      while (!i) {
        array_[i.get()] = replace;
        i               = findn(value, n);
        n++;
      }
    }

    bool operator==(const Array &other) const {
      for (usize i = 0; i < N; i++) {
        if (array_[i] != other[i]) {
          return false;
        }
      }

      return true;
    }

    bool operator!=(const Array &other) const {
      return !(*this == other);
    }

    T *begin() {
      return array_;
    }

    T *end() {
      return array_ + N;
    }

    const T *begin() const {
      return array_;
    }

    const T *end() const {
      return array_ + N;
    }
  };
}
