#include "app.hpp"

#include "debug/log.hpp"
#include "ecs/ecs_common.hpp"
#include "ecs/ecs_graphics.hpp"

namespace Flock {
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

    Maybe renderer = Graphics::WebGPURenderer::make(*window, config.renderer_config);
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

  void App::collect_renderers(ECS::World &world, ECS::Entity entity) {
    if (!world.get<ECS::MeshRenderer>(entity)) {
      return;
    }

    if (!world.get_resource<ECS::RenderScene>()) {
      return;
    }

    ECS::RenderCommand cmd{};
    if (world.has<ECS::Transform>(entity)) {
      cmd.transform = world.get<ECS::Transform>(entity)->to_matrix();
    }

    cmd.renderer = *world.get<ECS::MeshRenderer>(entity);
    world.get_resource<ECS::RenderScene>()->opaque.push(cmd);
  }

  void App::collect_lights(ECS::World &world, ECS::Entity entity) {
    if (!world.get_resource<ECS::RenderScene>()) {
      return;
    }

    if (world.has<ECS::PointLight>(entity) && world.has<ECS::Transform>(entity)) {
      Light light{};
      auto  [intensity, range, falloff] = *world.get<ECS::PointLight>(entity);

      light.position  = world.get<ECS::Transform>(entity)->position;
      light.intensity = intensity;
      light.range     = range;
      light.falloff   = falloff;

      world.get_resource<ECS::RenderScene>()->lights.push(light);
    }

    if (world.get<ECS::DirectLight>(entity)) {
      Light light{};
      auto  [direction, intensity, range] = *world.get<ECS::DirectLight>(entity);

      light.position  = -direction.normalized();
      light.intensity = intensity;
      light.range     = range;
      light.falloff   = 0.0f;

      world.get_resource<ECS::RenderScene>()->lights.push(light);
    }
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
    current_world_.add_system<ECS::MeshRenderer>(ECS::Stage::Update, collect_renderers);
    current_world_.add_system<ECS::PointLight>(ECS::Stage::Update, collect_lights);
    current_world_.add_system<ECS::DirectLight>(ECS::Stage::Update, collect_lights);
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
    resource_cache_.set_loader(asset_loader_);
    resource_cache_.set_renderer(renderer_);

    ECS::Camera &         cam          = *current_world_.get_resource<ECS::Camera>();
    ECS::RenderScene &    scene        = *current_world_.get_resource<ECS::RenderScene>();
    Graphics::RenderScene render_scene = {};

    f32 aspect_ratio = f32(window_.width()) / f32(window_.height());

    render_scene.view = cam.transform.to_view_matrix();
    if (cam.projection == Projection::Orthographic) {
      render_scene.projection = Matrix4f::orthographic(cam.size, aspect_ratio, cam.near, cam.far);
    } else {
      render_scene.projection = Matrix4f::perspective(cam.fov_y, aspect_ratio, cam.near, cam.far);
    }

    for (auto [transform, renderer]: scene.opaque) {
      Graphics::RenderCommand render_cmd{};

      Material *material = asset_loader_.resolve(renderer.material);
      if (!material) {
        continue;
      }

      render_cmd.transform = transform;
      render_cmd.mesh      = resource_cache_.resolve(renderer.mesh);
      render_cmd.shader    = resource_cache_.resolve(material->shader);
      render_cmd.color     = material->color;
      render_cmd.roughness = material->roughness;
      render_cmd.metallic  = material->metallic;
      if (material->color_texture) {
        render_cmd.color_texture = resource_cache_.resolve(material->color_texture.get());
      }
      if (material->roughness_texture) {
        render_cmd.roughness_texture = resource_cache_.resolve(material->roughness_texture.get());
      }
      if (material->metallic_texture) {
        render_cmd.metallic_texture = resource_cache_.resolve(material->metallic_texture.get());
      }
      if (material->normal_texture) {
        render_cmd.normal_texture = resource_cache_.resolve(material->normal_texture.get());
      }

      render_scene.opaque_queue.push(render_cmd);
    }

    render_scene.lights = scene.lights;
    renderer_.render(render_scene);
    scene = {};
  }
}
