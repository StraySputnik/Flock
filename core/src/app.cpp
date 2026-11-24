#include "app.hpp"

#include "debug/log.hpp"
#include "ecs/ecs_common.hpp"
#include "ecs/ecs_graphics.hpp"

namespace Flock {
  static constexpr auto ASSET_DIRECTORY = "../../assets/";

  App App::create(const AppConfig &cfg) {
    App app{};
    app.config_       = cfg;
    app.window_       = SDLWindow::create(cfg.window_config).move();
    app.asset_loader_ = Asset::Loader::create(ASSET_DIRECTORY).move();
    return app;
  }

  App &App::add_system(ECS::Stage stage, ECS::WorldSysFunc system) {
    current_world_.add_system(stage, system);
    return *this;
  }

  App &App::add_system(ECS::Stage stage, ECS::MutWorldSysFunc system) {
    current_world_.add_system(stage, system);
    return *this;
  }

  void App::run() {
    start();

    while (is_running()) {
      update();
      render();
    }

    end();
  }

  bool App::is_running() const {
    return !window_.should_close();
  }

  void App::start() {
    LOG_INF("%s", "Starting Application...");

    current_world_.register_comps<
      ECS::Transform,
      ECS::PointLight,
      ECS::DirectLight,
      ECS::Camera,
      ECS::MeshRenderer
    >();

    current_world_.add_resource<ECS::RenderScene>();
    current_world_.add_resource<ECS::Camera>();
    current_world_.execute(ECS::Stage::Start);
  }

  void App::end() {
    LOG_INF("%s", "Terminating Application...");
    current_world_.execute(ECS::Stage::End);
  }

  void App::update() {
    Vec<OwnedRef<Event>> events = SDL::poll_events();
    window_.consume_events(events);
    current_world_.execute(ECS::Stage::Update);
  }

  void App::render() {
    current_world_.execute(ECS::Stage::Render);
  }
}
