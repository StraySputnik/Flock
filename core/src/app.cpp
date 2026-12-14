#include "app.hpp"

#include "platform/sdl.hpp"
#include "time/time.hpp"

namespace Flock {
  f32 Clock::time() const { return f32(current_time_ns_ - start_time_ns_) / 1'000'000'000.0; }

  f32 Clock::delta_time() const { return f32(current_time_ns_ - prev_time_ns_) / 1'000'000'000.0; }

  void Clock::reset() { start_time_ns_ = current_time_ns_ = current_time_ns_ = 0; }

  void Clock::set_time_ns(i64 time) {
    prev_time_ns_    = current_time_ns_;
    current_time_ns_ = time;

    if (start_time_ns_ == 0) {
      start_time_ns_ = time;
    }

    if (prev_time_ns_ == 0) {
      prev_time_ns_ = time;
    }
  }

  void RenderPlugin::build(App &app) {
    app.register_comps<Transform, PointLight, DirectLight, Camera, MeshRenderer>();

    app.add_resource<Camera>()
        .add_resource<AmbientLight>()
        .add_system(ECS::Stage::Render, collect_camera)
        .add_system<MeshRenderer>(ECS::Stage::Render, collect_renderers)
        .add_system<PointLight>(ECS::Stage::Render, collect_lights)
        .add_system<DirectLight>(ECS::Stage::Render, collect_lights);
  }

  void RenderPlugin::collect_renderers(ECS::World &world, ECS::Entity entity) {
    if (!world.has<MeshRenderer>(entity)) {
      return;
    }

    Assets              &assets   = *world.get_resource<Assets>();
    RenderResourceCache &cache    = *world.get_resource<RenderResourceCache>();
    MeshRenderer        &renderer = *world.get<MeshRenderer>(entity);

    if (!assets.resolve(renderer.material)) {
      // TODO: Set to invalid material
      return;
    }

    Material &material = *assets.resolve(renderer.material);

    RenderObject obj{};
    if (world.has<Transform>(entity)) {
      obj.transform = world.get<Transform>(entity)->matrix();
    }

    obj.mesh      = cache.resolve(renderer.mesh);
    obj.shader    = cache.resolve(material.shader);
    obj.color     = material.color;
    obj.roughness = material.roughness;
    obj.metallic  = material.metallic;
    if (material.color_texture) {
      obj.color_texture = cache.resolve(material.color_texture->image);
      obj.color_sampler = cache.resolve(material.color_texture->sampler);
    }
    if (material.roughness_texture) {
      obj.roughness_texture = cache.resolve(material.roughness_texture->image);
      obj.roughness_sampler = cache.resolve(material.roughness_texture->sampler);
    }
    if (material.metallic_texture) {
      obj.metallic_texture = cache.resolve(material.metallic_texture->image);
      obj.metallic_sampler = cache.resolve(material.metallic_texture->sampler);
    }
    if (material.normal_texture) {
      obj.normal_texture = cache.resolve(material.normal_texture->image);
      obj.normal_sampler = cache.resolve(material.normal_texture->sampler);
    }

    // TODO: Transparent flag
    world.get_resource<SceneGraph>()->opaque_objects.push(obj);
  }

  void RenderPlugin::collect_lights(ECS::World &world, ECS::Entity entity) {
    if (!world.has<Transform>(entity)) {
      return;
    }

    if (world.has<PointLight>(entity)) {
      Graphics::Light light{};
      light.type      = Graphics::LightType::Point;
      light.point     = *world.get<PointLight>(entity);
      light.transform = *world.get<Transform>(entity);
      world.get_resource<SceneGraph>()->lights.push(light);
    }

    if (world.has<DirectLight>(entity)) {
      Graphics::Light light{};
      light.type      = Graphics::LightType::Direct;
      light.direct    = *world.get<DirectLight>(entity);
      light.transform = *world.get<Transform>(entity);
      world.get_resource<SceneGraph>()->lights.push(light);
    }
  }

  void RenderPlugin::collect_camera(ECS::World &world) {
    if (world.has_resource<Camera>()) {
      world.get_resource<SceneGraph>()->camera = *world.get_resource<Camera>();
    }
  }

  Maybe<App> App::make(const AppConfig &config) {
    Maybe window = SDLWindow::make(config.window_config);
    if (!window) {
      LOG_ERR("Failed to create app: %s", "Window creation failed");
      return {};
    }

    Maybe loader = AssetLoader::make(config.asset_path.c_str());
    if (!loader) {
      LOG_ERR("Failed to create app: %s", "Asset loader creation failed");
      return {};
    }

    Maybe renderer = WebGPURenderer::make(*window, config.renderer_config);
    if (!renderer) {
      LOG_ERR("Failed to create app: %s", "Renderer creation failed");
      return {};
    }

    App app(loader.move(), window.move(), renderer.move());
    app.config_ = config;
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

  bool App::is_running() const { return !window_.should_close(); }

  void App::start() {
    current_world_.add_resource<SceneGraph>();
    current_world_.add_resource<RenderResourceCache>();
    current_world_.add_resource(Assets{asset_loader_});
    current_world_.add_resource<Clock>();

    LOG_INF("%s", "Starting Application...");
    current_world_.execute(ECS::Stage::Start);
  }

  void App::end() {
    LOG_INF("%s", "Terminating Application...");
    current_world_.execute(ECS::Stage::End);
  }

  void App::update() {
    Vec<OwnedRef<Event>> events = SDL::poll_events();
    window_.consume_events(events);

    current_world_.get_resource<Clock>()->set_time_ns(Time::monotonic_now_ns());
    current_world_.execute(ECS::Stage::Update);
  }

  void App::render() {
    current_world_.get_resource<RenderResourceCache>()->set_loader(asset_loader_);
    current_world_.get_resource<RenderResourceCache>()->set_renderer(renderer_);
    current_world_.get_resource<RenderResourceCache>()->collect();

    current_world_.execute(ECS::Stage::Render);

    if (window_.width() != prev_window_width_ || window_.height() != prev_window_height_) {
      renderer_.resize_viewport(window_.width(), window_.height());
      prev_window_width_  = window_.width();
      prev_window_height_ = window_.height();
    }

    SceneGraph &scene = *current_world_.get_resource<SceneGraph>();
    renderer_.render(scene);
    scene.opaque_objects      = {};
    scene.transparent_objects = {};
    scene.lights              = {};
  }
} // namespace Flock
