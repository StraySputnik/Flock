#include "common.hpp"

namespace Flock {
  static TypeID current_type_id = 0;

  TypeID get_next_type_id() { return current_type_id++; }
} // namespace Flock
