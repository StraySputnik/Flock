#pragma once

#include "collect/string.hpp"
#include "common.hpp"
#include "event/event.hpp"

namespace Flock {
  using WindowID = u32;

  class WindowEvent : public Event {
    WindowID window_id_ = 0;

  public:
    EVENT(WindowEvent)

    explicit WindowEvent(WindowID id) : window_id_(id) {}

    WindowID get_window_id() const { return window_id_; }
  };

  class WindowClosedEvent : public WindowEvent {
  public:
    EVENT(WindowClosedEvent)

    explicit WindowClosedEvent(WindowID id) : WindowEvent(id) {}
  };

  struct FLK_API WindowConfig {
    String name   = String("Flock");
    u16    width  = 960;
    u16    height = 640;
  };

  enum class WindowSystem { Win32, Metal, Wayland, Xlib };

  struct FLK_API NativeWindow {
    WindowSystem system;
    void        *display    = nullptr;
    void        *handle     = nullptr;
    void        *hinstance  = nullptr;
    uint64_t     xlibWindow = 0;
  };

  class FLK_API Window {
  public:
    virtual ~Window() = default;

    virtual void resize(u16 w, u16 h)         = 0;
    virtual void rename(StringSlice new_name) = 0;

    virtual u16          width() const                          = 0;
    virtual u16          height() const                         = 0;
    virtual StringSlice  title() const                          = 0;
    virtual WindowID     id() const                             = 0;
    virtual bool         should_close() const                   = 0;
    virtual NativeWindow native_window() const                  = 0;
    virtual void         consume_events(Vec<OwnedRef<Event>> &) = 0;
  };
} // namespace Flock
