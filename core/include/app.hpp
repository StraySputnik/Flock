#pragma once

#include "common.hpp"
#include "asset/asset.hpp"
#include "ecs/world.hpp"
#include "graphics/sokol/sokol_renderer.hpp"
#include "platform/window.hpp"
#include "platform/sdl/sdl_window.hpp"

namespace Flock {
  struct AppConfig {
    WindowConfig window_config = {};
  };

  class FLK_API App {
    AppConfig       config_        = {};
    ECS::World      current_world_ = {};
    SDL::Window     window_        = {};
    AssetLoader     asset_loader_  = {};
    Sokol::Renderer renderer_      = {};

  public:
    static App create(const AppConfig &cfg = {});

    void run();

  private:
    [[nodiscard]] bool is_running() const;

    void start();
    void end();
    void update();
    void render();
  };
}
