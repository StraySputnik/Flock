#pragma once

#include "common.hpp"
#include "event/event.hpp"

namespace Flock::Input {
  enum class Key : u8 {
    Unknown = 0,
    Backspace,
    Tab,
    Clear,
    Return,
    Pause,
    Escape,
    Space,
    Exclaim,
    Quote,
    Hash,
    Dollar,
    Ampersand,
    Apostrophe,
    LeftParen,
    RightParen,
    Asterisk,
    Plus,
    Comma,
    Minus,
    Period,
    Slash,
    A0,
    A1,
    A2,
    A3,
    A4,
    A5,
    A6,
    A7,
    A8,
    A9,
    Colon,
    Semicolon,
    Less,
    Equals,
    Greater,
    Question,
    At,
    LeftBracket,
    RightBracket,
    Caret,
    Underscore,
    Grave,
    A,
    B,
    C,
    D,
    E,
    F,
    G,
    H,
    I,
    J,
    K,
    L,
    M,
    N,
    O,
    P,
    Q,
    R,
    S,
    T,
    U,
    V,
    W,
    X,
    Y,
    Z,
    Delete,
    KP0,
    KP1,
    KP2,
    KP3,
    KP4,
    KP5,
    KP6,
    KP7,
    KP8,
    KP9,
    KPPeriod,
    KPDivide,
    KPMultiply,
    KPMinus,
    KPPlus,
    KPEnter,
    KPEquals,
    Up,
    Down,
    Right,
    Left,
    Insert,
    Home,
    End,
    PageUp,
    PageDown,
    F1,
    F2,
    F3,
    F4,
    F5,
    F6,
    F7,
    F8,
    F9,
    F10,
    F11,
    F12,
    F13,
    F14,
    F15,
    NumLock,
    CapsLock,
    ScrollLock,
    RightShift,
    LeftShift,
    RightControl,
    LeftControl,
    RightAlt,
    LeftAlt,
    RightMeta,
    LeftMeta,
    LeftSuper,
    RightSuper,
    Mode,
    Help,
    PrintScreen,
    SysReq,
    Menu,
    Power,
    CurrencyUnit,
    CurrencySubunit,
  };

  enum class MouseButton {
    Unknown = 0,
    Mouse1,
    Mouse2,
    Mouse3,
    Mouse4,
    Mouse5,
    Mouse6,
    Mouse7,
    Mouse8,
    Left   = Mouse1,
    Right  = Mouse2,
    Middle = Mouse3,
  };


  class FLK_API KeyPressedEvent : public Event {
    Key key_ = Key::Unknown;

  public:
    EVENT(KeyPressedEvent)

    KeyPressedEvent(Key key) : key_(key) {}

    Key key() const;
  };


  class FLK_API KeyReleasedEvent : public Event {
    Key key_ = Key::Unknown;

  public:
    EVENT(KeyReleasedEvent)

    KeyReleasedEvent(Key key) : key_(key) {}

    Key key() const;
  };


  class FLK_API MouseButtonPressedEvent : public Event {
    MouseButton button_ = MouseButton::Unknown;

  public:
    EVENT(MouseButtonPressedEvent)

    MouseButtonPressedEvent(MouseButton button) : button_(button) {}

    MouseButton button() const;
  };


  class FLK_API MouseButtonReleasedEvent : public Event {
    MouseButton button_ = MouseButton::Unknown;

  public:
    EVENT(MouseButtonReleasedEvent)

    MouseButtonReleasedEvent(MouseButton button) : button_(button) {}

    MouseButton button() const;
  };

  class FLK_API CursorMovedEvent : public Event {
    u32 new_x_ = 0;
    u32 new_y_ = 0;

  public:
    EVENT(CursorMovedEvent)

    CursorMovedEvent(u32 new_x, u32 new_y) : new_x_(new_x), new_y_(new_y) {}

    u32 new_x() const;
    u32 new_y() const;
  };
} // namespace Flock::Input

namespace Flock {
  using namespace Input;
}
