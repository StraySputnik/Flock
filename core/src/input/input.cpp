#include "input/input.hpp"

namespace Flock::Input {
  Key KeyPressedEvent::key() const { return key_; }
  Key KeyReleasedEvent::key() const { return key_; }

  MouseButton MouseButtonPressedEvent::button() const { return button_; }
  MouseButton MouseButtonReleasedEvent::button() const { return button_; }

  u32 CursorMovedEvent::new_x() const { return new_x_; }
  u32 CursorMovedEvent::new_y() const { return new_y_; }
} // namespace Flock::Input
