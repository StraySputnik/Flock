#include "platform/sdl_window.hpp"

#include <SDL3/SDL.h>

namespace Flock {
  static bool start_sdl() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
      return false;
    }

    return true;
  }

  static void stop_sdl() {
    SDL_Quit();
  }

  Vec<OwnedRef<Event>> SDL::poll_events() {
    Vec<OwnedRef<Event>> stack = {};
    SDL_Event            event = {};
    while (SDL_PollEvent(&event)) {
      switch (event.type) {
        case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
          OwnedRef<Event> e = OwnedRef<Event>::from_value(WindowClosedEvent{event.window.windowID});
          stack.push(std::move(e));
          break;
        }
        default:
          break;
      }
    }

    return stack;
  }

  Maybe<SDLWindow> SDLWindow::create(WindowConfig config) {
    if (window_count_ == 0) {
      ASSERT(start_sdl(), "Failed to initialize SDL");
    }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if constexpr (MAC_OS) {
      flags |= SDL_WINDOW_METAL;
    }

    SDL_Window *window_ptr = SDL_CreateWindow(
      config.name.first(),
      config.width,
      config.height,
      flags
    );

    if (!window_ptr) {
      return {};
    }

    SDLWindow window{};
    window.window_ptr_   = window_ptr;
    window.config_       = config;
    window.should_close_ = false;

    window_count_++;
    return window;
  }

  SDLWindow::SDLWindow(SDLWindow &&other) noexcept {
    window_ptr_         = other.window_ptr_;
    config_             = other.config_;
    should_close_       = other.should_close_;
    events_             = std::move(other.events_);
    other.window_ptr_   = nullptr;
    other.config_       = {};
    other.should_close_ = true;
  }

  SDLWindow &SDLWindow::operator=(SDLWindow &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    window_ptr_         = other.window_ptr_;
    config_             = other.config_;
    should_close_       = other.should_close_;
    events_             = std::move(other.events_);
    other.window_ptr_   = nullptr;
    other.config_       = {};
    other.should_close_ = true;

    return *this;
  }

  SDLWindow::~SDLWindow() {
    release();
  }

  void SDLWindow::release() {
    if (!window_ptr_) {
      return;
    }

    if (window_count_ == 0) {
      stop_sdl();
    }

    SDL_DestroyWindow((SDL_Window *) window_ptr_);
    window_ptr_   = nullptr;
    should_close_ = false;
    window_count_--;
  }

  void SDLWindow::resize(u16 w, u16 h) {
    SDL_SetWindowSize((SDL_Window *) window_ptr_, w, h);
  }

  void SDLWindow::rename(StringSlice new_name) {
    SDL_SetWindowTitle((SDL_Window *) window_ptr_, new_name.first());
  }

  void SDLWindow::consume_events(Vec<OwnedRef<Event>> &events) {
    Vec<OwnedRef<Event>> new_stack = {};
    new_stack.reserve(events.len());
    while (!events.is_empty()) {
      OwnedRef<Event> event        = events.pop().move();
      const auto *    window_event = (WindowEvent *) (event.get());
      if (window_event->get_window_id() == id()) {
        if (event->get_type_id() == get_type_id<WindowClosedEvent>()) {
          should_close_ = true;
        }

        events_.push(std::move(event));
      } else {
        new_stack.push(std::move(event));
      }
    }

    events = std::move(new_stack);
  }

  u16 SDLWindow::width() const {
    i32 w;
    SDL_GetWindowSize((SDL_Window *) window_ptr_, &w, nullptr);
    return w;
  }

  u16 SDLWindow::height() const {
    i32 h;
    SDL_GetWindowSize((SDL_Window *) window_ptr_, nullptr, &h);
    return h;
  }

  StringSlice SDLWindow::title() const {
    const char *c_str = SDL_GetWindowTitle((SDL_Window *) window_ptr_);
    return StringSlice::create(c_str, strlen(c_str));
  }

  WindowID SDLWindow::id() const {
    return SDL_GetWindowID((SDL_Window *) window_ptr_);
  }

  bool SDLWindow::should_close() const {
    return should_close_;
  }

  NativeWindow SDLWindow::native_window() const {
    SDL_PropertiesID p = SDL_GetWindowProperties((SDL_Window *) window_ptr_);
    NativeWindow     native{};

#if defined(_WIN32)
    native.system    = WindowSystem::Win32;
    native.handle    = SDL_GetPointerProperty(p, SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
    native.hinstance = GetModuleHandle(nullptr);
#elif defined(__APPLE__)
    native.system = WindowSystem::Metal;
    native.handle = SDL_Metal_GetLayer(SDL_Metal_CreateView(window));
#else
    const char *drv = SDL_GetCurrentVideoDriver();
    if (drv && strcmp(drv, "wayland") == 0) {
      native.system  = WindowSystem::Wayland;
      native.display = SDL_GetPointerProperty(p, SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, nullptr);
      native.handle  = SDL_GetPointerProperty(p, SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, nullptr);
    } else {
      native.system     = WindowSystem::Xlib;
      native.display    = SDL_GetPointerProperty(p, SDL_PROP_WINDOW_X11_DISPLAY_POINTER, nullptr);
      native.xlibWindow = (uint64_t) SDL_GetNumberProperty(p, SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
    }
#endif

    return native;
  }
}
