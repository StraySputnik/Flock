#include "random.hpp"

#include <random>

namespace Flock {
  u64 random_u64() {
    std::random_device dev;
    std::mt19937       rng(dev());
    return rng();
  }

  u32 random_u32() {
    std::random_device                                       dev;
    std::mt19937                                             rng(dev());
    std::uniform_int_distribution<std::mt19937::result_type> dist(0, MAX_U32);
    u64                                                      num = dist(rng);
    return u32(num);
  }

  i64 random_i64() {
    return i64(random_u64());
  }

  i32 random_i32() {
    return i32(random_u32());
  }
}
