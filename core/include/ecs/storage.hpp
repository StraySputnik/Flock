#pragma once

#include "common.hpp"
#include "collect/vec.hpp"

namespace Flock::ECS {
  static constexpr usize GROUP_DEFAULT_CAPACITY = 32;

  template<typename T>
  class Storage {
    Vec<usize> sparse_ = {};
    Vec<usize> dense_  = {};
    Vec<T>     data_   = {};

  public:
    static Storage create(usize cap = GROUP_DEFAULT_CAPACITY) {
      Storage group{};
      group.sparse_ = Vec<usize>::with_capacity(cap);
      group.dense_  = Vec<usize>::with_capacity(cap);
      group.data_   = Vec<T>::with_capacity(cap);
      return group;
    }

    void insert(usize idx, T element) {
      if (idx >= sparse_.len()) {
        sparse_.resize(idx + 1, INVALID);
      }

      ASSERT(sparse_[idx] == INVALID, "Insert on an existing element");

      sparse_[idx] = dense_.len();
      dense_.push(idx);
      data_.push(element);
    }

    T *get(usize idx) {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return nullptr;
      }

      return data_.get(sparse_[idx]);
    }

    const T *get(usize idx) const {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return nullptr;
      }

      return data_.get(sparse_[idx]);
    }

    bool has(usize idx) const {
      return get(idx) != nullptr;
    }

    void remove(usize idx) {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return;
      }

      usize dense_idx = sparse_[idx];
      if (dense_idx != dense_.len() - 1) {
        sparse_[*dense_.last()] = dense_idx;
      }

      dense_.swap_remove(dense_idx);
      data_.swap_remove(dense_idx);

      sparse_[idx] = INVALID;
    }

    const Vec<usize> &sparse() const {
      return sparse_;
    }

    const Vec<usize> &dense() const {
      return dense_;
    }

    const Vec<T> &data() const {
      return data_;
    }
  };
}
