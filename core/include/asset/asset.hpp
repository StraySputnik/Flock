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

    Handle() = default;

    explicit Handle(ID id) : id(id) {}

    explicit Handle(const char *filepath) { id = hash(filepath, strlen(filepath)); }

    bool is_valid() const { return id != INVALID_ID; }
    bool is_invalid() const { return id == INVALID_ID; }

    bool operator==(const Handle &other) const { return id == other.id; }
    bool operator!=(const Handle &other) const { return id != other.id; }
  };
} // namespace Flock::Asset

namespace Flock {
  using AssetID = Asset::ID;

  template<typename T>
  using AssetHandle = Asset::Handle<T>;
} // namespace Flock
