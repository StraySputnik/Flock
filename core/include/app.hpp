#pragma once

#include "common.hpp"
#include "asset/loader.hpp"
#include "ecs/world.hpp"
#include "platform/window.hpp"
#include "platform/sdl_window.hpp"

namespace Flock {
  struct FLK_API AppConfig {
    WindowConfig window_config = {};
  };

  class FLK_API App {
    AppConfig          config_        = {};
    ECS::World         current_world_ = {};
    SDLWindow        window_        = {};
    Asset::Loader asset_loader_  = {};

  public:
    static App create(const AppConfig &cfg = {});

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
    bool is_running() const;

    void start();
    void end();
    void update();
    void render();
  };
}
