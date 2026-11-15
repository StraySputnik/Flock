#include "app.hpp"

#include "debug/log.hpp"

static constexpr auto ASSET_DIRECTORY = "../../assets/";

namespace Flock {
  App App::create(const AppConfig &cfg) {
    if (!Debug::Logger::get("Flock")) {
      Debug::Logger::create("Flock", {});
    }

    App app{};
    app.config_       = cfg;
    app.window_       = SDL::Window::create(cfg.window_config).move();
    app.renderer_     = Sokol::Renderer::create(app.window_).move();
    app.asset_loader_ = AssetLoader::create(ASSET_DIRECTORY).move();
    return app;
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
  }

  void App::end() {
    LOG_INF("%s", "Terminating Application...");
  }

  void App::update() {
    Vec<OwnedRef<Event>> events = SDL::Window::poll_events();
    window_.consume_events(events);
  }

  void App::render() {
    const Mesh *    mesh   = asset_loader_.resolve(AssetHandle<Mesh>::from_path("dragon.obj"));
    const Material *mat    = asset_loader_.resolve(AssetHandle<Material>::from_path("mat.mat"));
    const Shader *  shader = asset_loader_.resolve(AssetHandle<Shader>::from_path(mat->shader_path));

    static RenderHandle<Mesh>     mesh_handle = renderer_.upload_mesh(*mesh).move();
    static RenderHandle<Material> mat_handle  = renderer_.upload_material(*mat, shader->source, {}).move();

    RenderScene scene{};
    scene.objects.push(RenderObject{
      .transform = Matrix4f::rotation(-25.0f, -25.0f, 0.0f) * Matrix4f::translation(0.0f, -0.5f, 2.0f),
      .mesh      = mesh_handle,
      .material  = mat_handle
    });

    renderer_.render(scene);
  }
}
