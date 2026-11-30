#pragma once

#include "common.hpp"
#include "hash.hpp"
#include "pair.hpp"
#include "vec.hpp"

namespace Flock {
  template<typename K, typename V>
  class HashMap {
    struct Bucket {
      usize      state_or_next_idx = INACTIVE_BUCKET;
      Pair<K, V> pair;

      bool is_active() const {
        return state_or_next_idx != INACTIVE_BUCKET;
      }
    };

    Vec<Bucket> buckets_           = {};
    Vec<Bucket> collision_buckets_ = {};
    usize       elem_count_        = 0;

  public:
    static constexpr usize INITIAL_VEC_LEN = 8;
    static constexpr f32   LOAD_FACTOR     = 0.5f;
    static constexpr usize INACTIVE_BUCKET = INVALID - 1;

    HashMap() {
      buckets_.resize(INITIAL_VEC_LEN);
    }

    void clear() {
      buckets_.clear();
      collision_buckets_.clear();
      elem_count_ = 0;
      buckets_.resize(INITIAL_VEC_LEN);
    }

    void release() {
      buckets_.release();
      collision_buckets_.release();
      elem_count_ = 0;
    }

    usize capacity() const {
      return buckets_.capacity() + collision_buckets_.capacity();
    }

    usize len() const {
      return elem_count_;
    }

    bool is_empty() const {
      return len() == 0;
    }

    void rehash() {
      if (buckets_.is_empty()) {
        return;
      }

      auto buckets = Vec<Bucket>(elem_count_);
      for (const auto &bucket: buckets_) {
        if (!bucket.is_active()) {
          continue;
        }

        buckets.push(bucket);
      }

      for (const auto &bucket: collision_buckets_) {
        if (!bucket.is_active()) {
          continue;
        }

        buckets.push(bucket);
      }

      buckets_.fill({});
      collision_buckets_.resize(0);

      for (const auto &bucket: buckets) {
        insert_impl(bucket.pair.first, bucket.pair.second);
      }
    }

    void resize(usize len) {
      if (len <= buckets_.len()) {
        return;
      }

      buckets_.resize(len);
      rehash();
    }

    void insert(const K &key, const V &value) {
      ASSERT(!get(key), "Insert on an existing element");

      if (buckets_.is_empty()) {
        buckets_.resize(INITIAL_VEC_LEN);
      }

      const f32 load_factor = static_cast<f32>(elem_count_) / static_cast<f32>(buckets_.len());
      if (load_factor > LOAD_FACTOR) {
        buckets_.reserve_exact(buckets_.len() * 0.5);
        resize(buckets_.capacity());
      }

      insert_impl(key, value);
      elem_count_++;
    }

    V *get(const K &key) {
      if (buckets_.is_empty()) {
        return nullptr;
      }

      Hash  h   = hash(key);
      usize idx = h % buckets_.len();

      Bucket *bucket = buckets_.get(idx);
      ASSERT(bucket, "Out of bounds access");

      while (bucket && bucket->is_active() && bucket->pair.first != key) {
        bucket = collision_buckets_.get(bucket->state_or_next_idx);
      }

      if (bucket && bucket->is_active()) {
        return &bucket->pair.second;
      }

      return nullptr;
    }

    const V *get(const K &key) const {
      if (buckets_.is_empty()) {
        return nullptr;
      }

      Hash  h   = hash(key);
      usize idx = h % buckets_.len();

      const Bucket *bucket = buckets_.get(idx);
      ASSERT(bucket, "Out of bounds access");

      while (bucket && bucket->is_active() && bucket->pair.first != key) {
        bucket = collision_buckets_.get(bucket->state_or_next_idx);
      }

      if (bucket && bucket->is_active()) {
        return &bucket->pair.second;
      }

      return nullptr;
    }

    bool has(const K &key) {
      return get(key) != nullptr;
    }

    V &operator[](const K &key) {
      if (!has(key)) {
        insert(key, {});
      }

      return *get(key);
    }

    const V &operator[](const K &key) const {
      ASSERT(has(key), "Key not found");
      return *get(key);
    }

    void remove(const K &key) {
      if (buckets_.is_empty()) {
        return;
      }

      Hash  h   = hash(key);
      usize idx = h % buckets_.len();

      Bucket *bucket = buckets_.get(idx);
      ASSERT(bucket, "Out of bounds access");

      while (bucket && bucket->is_active() && bucket->pair.first != key) {
        bucket = collision_buckets_.get(bucket->state_or_next_idx);
      }

      if (!bucket || !bucket->is_active()) {
        return;
      }

      if (bucket->state_or_next_idx != INVALID && bucket->is_active()) {
        *bucket = std::move(collision_buckets_[bucket->state_or_next_idx]);
      } else {
        bucket->state_or_next_idx = INACTIVE_BUCKET;
        bucket->pair.first        = {};
        bucket->pair.second       = {};
      }
    }

    class Iter {
      HashMap *map_;
      usize    idx_;

      usize total() const { return map_->buckets_.len() + map_->collision_buckets_.len(); }

      Bucket &at(usize i) const {
        const usize n = map_->buckets_.len();
        return i < n ? map_->buckets_[i] : map_->collision_buckets_[i - n];
      }

      void skip() {
        while (idx_ < total() && !at(idx_).is_active()) {
          ++idx_;
        }
      }

    public:
      Iter(HashMap &map, usize idx) : map_(&map), idx_(idx) { skip(); }

      Pair<K, V> &operator*() const { return at(idx_).pair; }
      Pair<K, V> *operator->() const { return &at(idx_).pair; }

      Iter &operator++() {
        ++idx_;
        skip();
        return *this;
      }

      Iter operator++(i32) {
        auto tmp = *this;
        ++*this;
        return tmp;
      }

      friend bool operator==(const Iter &a, const Iter &b) { return a.idx_ == b.idx_; }
    };

    class ConstIter {
      const HashMap *map_;
      usize          idx_;

      usize total() const { return map_->buckets_.len() + map_->collision_buckets_.len(); }

      const Bucket &at(usize i) const {
        const usize n = map_->buckets_.len();
        return i < n ? map_->buckets_[i] : map_->collision_buckets_[i - n];
      }

      void skip() {
        while (idx_ < total() && !at(idx_).is_active()) {
          ++idx_;
        }
      }

    public:
      ConstIter(const HashMap &map, usize idx) : map_(&map), idx_(idx) { skip(); }

      const Pair<K, V> &operator*() const { return at(idx_).pair; }
      const Pair<K, V> *operator->() const { return &at(idx_).pair; }

      ConstIter &operator++() {
        ++idx_;
        skip();
        return *this;
      }

      ConstIter operator++(i32) {
        auto tmp = *this;
        ++*this;
        return tmp;
      }

      friend bool operator==(const ConstIter &a, const ConstIter &b) { return a.idx_ == b.idx_; }
    };

    Iter begin() {
      return Iter(*this, 0);
    }

    Iter end() {
      return Iter(*this, buckets_.len() + collision_buckets_.len());
    }

    ConstIter begin() const {
      return ConstIter(*this, 0);
    }

    ConstIter end() const {
      return ConstIter(*this, buckets_.len() + collision_buckets_.len());
    }

  private:
    void insert_impl(K key, V value) {
      Hash  h   = hash(key);
      usize idx = h % buckets_.len();

      auto *bucket = buckets_.get(idx);
      ASSERT(bucket, "Out of bounds access");

      if (bucket->is_active()) {
        collision_buckets_.push(Bucket{.state_or_next_idx = INVALID, .pair = {key, value}});
        while (bucket->state_or_next_idx != INVALID && bucket->is_active()) {
          bucket = collision_buckets_.get(bucket->state_or_next_idx);
        }

        bucket->state_or_next_idx = collision_buckets_.len() - 1;
      } else {
        bucket->state_or_next_idx = INVALID;
        bucket->pair.first        = key;
        bucket->pair.second       = value;
      }
    }
  };
}
