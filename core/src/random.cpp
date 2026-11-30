#include "random.hpp"

#include <random>

namespace Flock {
  u64 random_u64() {
    return rand() * rand();
  }

  u32 random_u32() {
    return rand();
  }

  i64 random_i64() {
    return i64(random_u64());
  }

  i32 random_i32() {
    return i32(random_u32());
  }
}
