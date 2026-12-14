#include "platform/sdl.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_keycode.h>

#include "debug/log.hpp"
#include "input/input.hpp"
#include "platform/window.hpp"

namespace Flock::SDL {
  Key sdl_key_to_flock(SDL_Keycode key) {
    switch (key) {
      case SDLK_BACKSPACE:
        return Key::Backspace;
      case SDLK_TAB:
        return Key::Tab;
      case SDLK_CLEAR:
        return Key::Clear;
      case SDLK_RETURN:
        return Key::Return;
      case SDLK_PAUSE:
        return Key::Pause;
      case SDLK_ESCAPE:
        return Key::Escape;
      case SDLK_SPACE:
        return Key::Space;
      case SDLK_EXCLAIM:
        return Key::Exclaim;
      case SDLK_DBLAPOSTROPHE:
        return Key::Quote;
      case SDLK_HASH:
        return Key::Hash;
      case SDLK_DOLLAR:
        return Key::Dollar;
      case SDLK_AMPERSAND:
        return Key::Ampersand;
      case SDLK_APOSTROPHE:
        return Key::Apostrophe;
      case SDLK_LEFTPAREN:
        return Key::LeftParen;
      case SDLK_RIGHTPAREN:
        return Key::RightParen;
      case SDLK_ASTERISK:
        return Key::Asterisk;
      case SDLK_PLUS:
        return Key::Plus;
      case SDLK_COMMA:
        return Key::Comma;
      case SDLK_MINUS:
        return Key::Minus;
      case SDLK_PERIOD:
        return Key::Period;
      case SDLK_SLASH:
        return Key::Slash;
      case SDLK_0:
        return Key::A0;
      case SDLK_1:
        return Key::A1;
      case SDLK_2:
        return Key::A2;
      case SDLK_3:
        return Key::A3;
      case SDLK_4:
        return Key::A4;
      case SDLK_5:
        return Key::A5;
      case SDLK_6:
        return Key::A6;
      case SDLK_7:
        return Key::A7;
      case SDLK_8:
        return Key::A8;
      case SDLK_9:
        return Key::A9;
      case SDLK_COLON:
        return Key::Colon;
      case SDLK_SEMICOLON:
        return Key::Semicolon;
      case SDLK_LESS:
        return Key::Less;
      case SDLK_EQUALS:
        return Key::Equals;
      case SDLK_GREATER:
        return Key::Greater;
      case SDLK_QUESTION:
        return Key::Question;
      case SDLK_AT:
        return Key::At;
      case SDLK_LEFTBRACKET:
        return Key::LeftBracket;
      case SDLK_RIGHTBRACKET:
        return Key::RightBracket;
      case SDLK_CARET:
        return Key::Caret;
      case SDLK_UNDERSCORE:
        return Key::Underscore;
      case SDLK_GRAVE:
        return Key::Grave;
      case SDLK_A:
        return Key::A;
      case SDLK_B:
        return Key::B;
      case SDLK_C:
        return Key::C;
      case SDLK_D:
        return Key::D;
      case SDLK_E:
        return Key::E;
      case SDLK_F:
        return Key::F;
      case SDLK_G:
        return Key::G;
      case SDLK_H:
        return Key::H;
      case SDLK_I:
        return Key::I;
      case SDLK_J:
        return Key::J;
      case SDLK_K:
        return Key::K;
      case SDLK_L:
        return Key::L;
      case SDLK_M:
        return Key::M;
      case SDLK_N:
        return Key::N;
      case SDLK_O:
        return Key::O;
      case SDLK_Q:
        return Key::Q;
      case SDLK_R:
        return Key::R;
      case SDLK_S:
        return Key::S;
      case SDLK_T:
        return Key::T;
      case SDLK_U:
        return Key::U;
      case SDLK_V:
        return Key::V;
      case SDLK_W:
        return Key::W;
      case SDLK_X:
        return Key::X;
      case SDLK_Y:
        return Key::Y;
      case SDLK_Z:
        return Key::Z;
      case SDLK_DELETE:
        return Key::Delete;
      case SDLK_KP_0:
        return Key::KP0;
      case SDLK_KP_1:
        return Key::KP1;
      case SDLK_KP_2:
        return Key::KP2;
      case SDLK_KP_3:
        return Key::KP3;
      case SDLK_KP_4:
        return Key::KP4;
      case SDLK_KP_5:
        return Key::KP5;
      case SDLK_KP_6:
        return Key::KP6;
      case SDLK_KP_7:
        return Key::KP7;
      case SDLK_KP_8:
        return Key::KP8;
      case SDLK_KP_9:
        return Key::KP9;
      case SDLK_KP_PERIOD:
        return Key::KPPeriod;
      case SDLK_KP_DIVIDE:
        return Key::KPDivide;
      case SDLK_KP_MULTIPLY:
        return Key::KPMultiply;
      case SDLK_KP_MINUS:
        return Key::KPMinus;
      case SDLK_KP_PLUS:
        return Key::KPPlus;
      case SDLK_KP_ENTER:
        return Key::KPEnter;
      case SDLK_KP_EQUALS:
        return Key::KPEquals;
      case SDLK_UP:
        return Key::Up;
      case SDLK_DOWN:
        return Key::Down;
      case SDLK_RIGHT:
        return Key::Right;
      case SDLK_LEFT:
        return Key::Left;
      case SDLK_INSERT:
        return Key::Insert;
      case SDLK_HOME:
        return Key::Home;
      case SDLK_END:
        return Key::End;
      case SDLK_PAGEUP:
        return Key::PageUp;
      case SDLK_PAGEDOWN:
        return Key::PageDown;
      case SDLK_F1:
        return Key::F1;
      case SDLK_F2:
        return Key::F2;
      case SDLK_F3:
        return Key::F3;
      case SDLK_F4:
        return Key::F4;
      case SDLK_F5:
        return Key::F5;
      case SDLK_F6:
        return Key::F6;
      case SDLK_F7:
        return Key::F7;
      case SDLK_F8:
        return Key::F8;
      case SDLK_F9:
        return Key::F9;
      case SDLK_F10:
        return Key::F10;
      case SDLK_F11:
        return Key::F11;
      case SDLK_F12:
        return Key::F12;
      case SDLK_F13:
        return Key::F13;
      case SDLK_F14:
        return Key::F14;
      case SDLK_F15:
        return Key::F15;
      case SDLK_NUMLOCKCLEAR:
        return Key::NumLock;
      case SDLK_CAPSLOCK:
        return Key::CapsLock;
      case SDLK_SCROLLLOCK:
        return Key::ScrollLock;
      case SDLK_RSHIFT:
        return Key::RightShift;
      case SDLK_LSHIFT:
        return Key::LeftShift;
      case SDLK_RCTRL:
        return Key::RightControl;
      case SDLK_LCTRL:
        return Key::LeftControl;
      case SDLK_RALT:
        return Key::RightAlt;
      case SDLK_LALT:
        return Key::LeftAlt;
      case SDLK_RMETA:
        return Key::RightMeta;
      case SDLK_LMETA:
        return Key::LeftMeta;
      case SDLK_RGUI:
        return Key::RightSuper;
      case SDLK_LGUI:
        return Key::LeftSuper;
      case SDLK_MODE:
        return Key::Mode;
      case SDLK_HELP:
        return Key::Help;
      case SDLK_PRINTSCREEN:
        return Key::PrintScreen;
      case SDLK_SYSREQ:
        return Key::SysReq;
      case SDLK_MENU:
        return Key::Menu;
      case SDLK_POWER:
        return Key::Power;
      case SDLK_CURRENCYUNIT:
        return Key::CurrencyUnit;
      case SDLK_CURRENCYSUBUNIT:
        return Key::CurrencySubunit;
      default:
        return Key::Unknown;
    }
  }

  MouseButton sdl_mouse_button_to_flock(SDL_MouseButtonFlags button) {
    switch (button) {
      case SDL_BUTTON_LEFT:
        return MouseButton::Left;
      case SDL_BUTTON_RIGHT:
        return MouseButton::Right;
      case SDL_BUTTON_MIDDLE:
        return MouseButton::Middle;
      case SDL_BUTTON_X1:
        return MouseButton::Mouse4;
      case SDL_BUTTON_X2:
        return MouseButton::Mouse5;
      default:
        return MouseButton::Unknown;
    }
  }

  Vec<OwnedRef<Event>> FLK_API poll_events() {
    Vec<OwnedRef<Event>> stack = {};
    SDL_Event            event = {};
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
          OwnedRef<Event> e = OwnedRef<Event>::make(WindowClosedEvent{event.window.windowID});
          stack.push(std::move(e));
          break;
        }
        case SDL_EVENT_KEY_DOWN: {
          OwnedRef<Event> e = OwnedRef<Event>::make(KeyPressedEvent{sdl_key_to_flock(event.key.key)});
          stack.push(std::move(e));
          LOG_INF("%s", "KEY DOWN");
          break;
        }
        case SDL_EVENT_KEY_UP: {
          OwnedRef<Event> e = OwnedRef<Event>::make(KeyReleasedEvent{sdl_key_to_flock(event.key.key)});
          stack.push(std::move(e));
          LOG_INF("%s", "KEY UP");
          break;
        }
        case SDL_EVENT_MOUSE_BUTTON_DOWN: {
          OwnedRef<Event> e =
              OwnedRef<Event>::make(MouseButtonPressedEvent{sdl_mouse_button_to_flock(event.button.button)});
          stack.push(std::move(e));
          LOG_INF("%s", "MOUSE DOWN");
          break;
        }
        case SDL_EVENT_MOUSE_BUTTON_UP: {
          OwnedRef<Event> e =
              OwnedRef<Event>::make(MouseButtonReleasedEvent{sdl_mouse_button_to_flock(event.button.button)});
          stack.push(std::move(e));
          LOG_INF("%s", "MOUSE UP");
          break;
        }
        case SDL_EVENT_MOUSE_MOTION: {
          OwnedRef<Event> e = OwnedRef<Event>::make(CursorMovedEvent(event.motion.x, event.motion.y));
          stack.push(std::move(e));
          LOG_INF("MOUSE MOVE %f %f", event.motion.x, event.motion.y);
          break;
        }
        default:
          break;
      }
    }

    return stack;
  }
} // namespace Flock::SDL
