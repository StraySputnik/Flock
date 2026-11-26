#pragma once

#include <cstring>

#include "common.hpp"
#include "hash.hpp"
#include "random.hpp"

namespace Flock::Asset {
  using ID = u64;

  static constexpr ID INVALID_ID = INVALID_64;

  template<typename T>
  struct Handle {
    ID id = INVALID_ID;

    bool is_valid() const { return id != INVALID_ID; }
    bool is_invalid() const { return id == INVALID_ID; }

    bool operator==(const Handle &other) const { return id == other.id; }
    bool operator!=(const Handle &other) const { return id != other.id; }
  };

  template<typename T>
  constexpr Handle<T> get(const char *filepath) {
    u64 id = hash(filepath, strlen(filepath));
    return Handle<T>{.id = id};
  }

  template<typename T>
  constexpr Handle<T> get() {
    u64 id = random_u64();
    return Handle<T>{.id = id};
  }
}

namespace Flock {
  using AssetID = Asset::ID;

  template<typename T>
  using AssetHandle = Asset::Handle<T>;
}
