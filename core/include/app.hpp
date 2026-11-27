#pragma once

#include "common.hpp"
#include "asset/loader.hpp"
#include "ecs/world.hpp"
#include "graphics/webgpu_renderer.hpp"
#include "platform/sdl_window.hpp"
#include "platform/window.hpp"

namespace Flock {
  struct FLK_API AppConfig {
    String                   asset_path      = String("../../assets/");
    WindowConfig             window_config   = {};
    Graphics::RendererConfig renderer_config = {};
  };

  class FLK_API App {
    AppConfig                config_        = {};
    ECS::World               current_world_ = {};
    Asset::Loader            asset_loader_;
    SDLWindow                window_;
    Graphics::WebGPURenderer renderer_;
    Graphics::ResourceCache  resource_cache_ = {};

  public:
    static Maybe<App> make(const AppConfig &config);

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

    void run();

  private:
    static void collect_renderers(ECS::World &world, ECS::Entity entity);
    static void collect_lights(ECS::World &world, ECS::Entity entity);

    explicit App(
      AssetLoader &&             asset_loader,
      SDLWindow &&               window,
      Graphics::WebGPURenderer &&renderer
    ) : asset_loader_(std::move(asset_loader)),
        window_(std::move(window)),
        renderer_(std::move(renderer)) {
    }

    bool is_running() const;

    void start();
    void end();
    void update();
    void render();
  };
}
