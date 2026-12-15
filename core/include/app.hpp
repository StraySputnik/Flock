#pragma once

#include "asset/loader.hpp"
#include "common.hpp"
#include "ecs/ecs.hpp"
#include "graphics/webgpu_renderer.hpp"
#include "input/input.hpp"
#include "platform/sdl_window.hpp"
#include "platform/window.hpp"

namespace Flock {
  class App;

  class FLK_API Assets {
    AssetLoader *asset_loader_ = nullptr;

  public:
    Assets() = default;

    explicit Assets(AssetLoader &loader) : asset_loader_(&loader) {}

    template<typename T>
    T *resolve(AssetHandle<T> handle) {
      if (!asset_loader_) {
        return nullptr;
      }

      return asset_loader_->resolve(handle);
    }
  };

  class FLK_API Clock {
    i64 start_time_ns_   = 0;
    i64 prev_time_ns_    = 0;
    i64 current_time_ns_ = 0;

  public:
    f32 time() const;
    f32 delta_time() const;

    void reset();
    void set_time_ns(i64 time);
  };

  class FLK_API InputState {
    HashMap<Key, bool>         keys_down_          = {};
    HashMap<MouseButton, bool> mouse_buttons_down_ = {};
    Vec2i                      cursor_pos_         = {};
    Vec2i                      cursor_delta_       = {};

  public:
    void consume_events(Vec<OwnedRef<Event>> &events);

    bool is_key_down(Key key) const;
    bool is_key_up(Key key) const;

    bool is_mouse_down(MouseButton button) const;
    bool is_mouse_up(MouseButton button) const;

    Vec2i cursor_pos() const;
    Vec2i cursor_delta() const;
  };

  class FLK_API Plugin {
  public:
    virtual ~Plugin()            = default;
    virtual void build(App &app) = 0;
  };

  class FLK_API RenderPlugin : public Plugin {
  public:
    void build(App &app) override;

  private:
    static void collect_renderers(ECS::World &world, ECS::Entity entity);
    static void collect_lights(ECS::World &world, ECS::Entity entity);
    static void collect_camera(ECS::World &world);
  };

  struct FLK_API AppConfig {
    String       asset_path      = String("assets/");
    WindowConfig window_config   = {};
    RenderConfig renderer_config = {};
  };

  class FLK_API App {
    AppConfig      config_        = {};
    ECS::World     current_world_ = {};
    Asset::Loader  asset_loader_;
    SDLWindow      window_;
    WebGPURenderer renderer_;
    u32            prev_window_width_  = 0;
    u32            prev_window_height_ = 0;

  public:
    static Maybe<App> make(const AppConfig &config);

    template<typename... Args>
    App &register_comps() {
      current_world_.register_comps<Args...>();
      return *this;
    }

    template<typename T>
    App &register_comp() {
      current_world_.register_comp<T>();
      return *this;
    }

    template<typename T>
    App &add_resource(const T &resource = {}) {
      current_world_.add_resource<T>(resource);
      return *this;
    }

    template<typename... Args>
    App &add_system(ECS::Stage stage, ECS::SysFunc system) {
      current_world_.add_system<Args...>(stage, system);
      return *this;
    }

    template<typename... Args>
    App &add_system(ECS::Stage stage, ECS::MutSysFunc system) {
      current_world_.add_system<Args...>(stage, system);
      return *this;
    }

    App &add_system(ECS::Stage stage, ECS::WorldSysFunc system);
    App &add_system(ECS::Stage stage, ECS::MutWorldSysFunc system);

    template<typename... Args>
    App &add_plugins() {
      (add_plugin<Args>, ...);
      return *this;
    }

    template<typename T>
    App &add_plugin() {
      T plugin{};
      plugin.build(*this);
      return *this;
    }

    void run();

  private:
    explicit App(AssetLoader &&asset_loader, SDLWindow &&window,
                 WebGPURenderer &&renderer) :
        asset_loader_(std::move(asset_loader)), window_(std::move(window)),
        renderer_(std::move(renderer)) {}

    bool is_running() const;

    void start();
    void end();
    void update();
    void render();
  };
} // namespace Flock
