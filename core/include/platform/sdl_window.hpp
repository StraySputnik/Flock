#pragma once

#include "common.hpp"
#include "event/event.hpp"
#include "platform/window.hpp"

namespace Flock {
  namespace SDL {
    Vec<OwnedRef<Event>> FLK_API poll_events();
  }

  class FLK_API SDLWindow : public Window {
    inline static usize window_count_ = 0;

    void *               window_ptr_   = nullptr;
    WindowConfig         config_       = {};
    bool                 should_close_ = false;
    Vec<OwnedRef<Event>> events_       = {};

  public:
    static Maybe<SDLWindow> create(WindowConfig config);

    SDLWindow()                  = default;
    SDLWindow(const SDLWindow &) = delete;
    SDLWindow(SDLWindow &&other) noexcept;
    SDLWindow &operator=(const SDLWindow &) = delete;
    SDLWindow &operator=(SDLWindow &&other) noexcept;
    ~SDLWindow() override;

    void release();
    void resize(u16 w, u16 h) override;
    void rename(StringSlice new_name) override;

    void consume_events(Vec<OwnedRef<Event>> &events) override;

    u16          width() const override;
    u16          height() const override;
    StringSlice  title() const override;
    WindowID     id() const override;
    bool         should_close() const override;
    NativeWindow native_window() const override;
  };
}
