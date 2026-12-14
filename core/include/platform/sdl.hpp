#pragma once

#include "common.hpp"
#include "event/event.hpp"

namespace Flock::SDL {
  Vec<OwnedRef<Event>> FLK_API poll_events();
} // namespace Flock::SDL
