#include "graphics/sokol/sokol_renderer.hpp"

#include "debug/log.hpp"

namespace Flock::Graphics {
  Maybe<Sokol::Renderer> Sokol::Renderer::create(Window &window, const RenderConfig &config) {
    if (renderer_count_ == 0) {
      // Init globals
      wgpu_ctx_  = WGPU::create_ctx(window).get();
      sokol_ctx_ = create_ctx(wgpu_ctx_, DEFAULT_SAMPLE_COUNT).get();
    }

    const WGPU::Surface surface = create_surface(wgpu_ctx_, window);

    Renderer renderer{};
    renderer.config_         = config;
    renderer.window_         = &window;
    renderer.surface_        = surface;
    renderer.surface_width_  = window.width();
    renderer.surface_height_ = window.height();
    renderer.update_targets();

    renderer_count_++;
    return renderer;
  }

  Sokol::Renderer::Renderer(Renderer &&other) noexcept {
    config_         = other.config_;
    window_         = other.window_;
    surface_        = other.surface_;
    msaa_target_    = other.msaa_target_;
    depth_target_   = other.depth_target_;
    surface_width_  = other.surface_width_;
    surface_height_ = other.surface_height_;

    other.config_         = {};
    other.window_         = nullptr;
    other.surface_        = {};
    other.msaa_target_    = {};
    other.depth_target_   = {};
    other.surface_width_  = 0;
    other.surface_height_ = 0;
  }

  Sokol::Renderer &Sokol::Renderer::operator=(Renderer &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    config_         = other.config_;
    window_         = other.window_;
    surface_        = other.surface_;
    msaa_target_    = other.msaa_target_;
    depth_target_   = other.depth_target_;
    surface_width_  = other.surface_width_;
    surface_height_ = other.surface_height_;

    other.config_         = {};
    other.window_         = nullptr;
    other.surface_        = {};
    other.msaa_target_    = {};
    other.depth_target_   = {};
    other.surface_width_  = 0;
    other.surface_height_ = 0;

    return *this;
  }

  Sokol::Renderer::~Renderer() {
    release();
  }

  void Sokol::Renderer::release() {
    if (!is_valid()) {
      return;
    }

    WGPU::release_texture(msaa_target_);
    WGPU::release_texture(depth_target_);
    WGPU::release_surface(surface_);

    renderer_count_--;
    if (renderer_count_ == 0) {
      // Release globals
      release_ctx(sokol_ctx_);
      WGPU::release_ctx(wgpu_ctx_);
    }
  }

  bool Sokol::Renderer::is_valid() const {
    return window_;
  }

  Maybe<RenderHandle<Graphics::Mesh>> Sokol::Renderer::upload_mesh(const Graphics::Mesh &mesh) {
    auto res = Sokol::upload_mesh(sokol_ctx_, mesh);
    if (!res) {
      return {};
    }

    auto [id, version] = res.move();
    return RenderHandle<Graphics::Mesh>{
      .id      = id,
      .version = version,
    };
  }

  Maybe<RenderHandle<Graphics::Material>> Sokol::Renderer::upload_material(
    const Graphics::Material &material,
    const String &            shader_source,
    HashMap<String, Image *>  images
  ) {
    auto res = Sokol::upload_material(sokol_ctx_, material, shader_source, images);
    if (!res) {
      return {};
    }

    auto [id, version] = res.move();
    return RenderHandle<Graphics::Material>{
      .id      = id,
      .version = version,
    };
  }

  void Sokol::Renderer::unload_mesh(RenderHandle<Graphics::Mesh> &mesh) {
    auto resource = Resource<Graphics::Mesh>{.id = mesh.id, .version = mesh.version};
    Sokol::unload_mesh(sokol_ctx_, resource);
  }

  void Sokol::Renderer::unload_material(RenderHandle<Graphics::Material> &material) {
    auto resource = Resource<Graphics::Material>{.id = material.id, .version = material.version};
    Sokol::unload_material(sokol_ctx_, resource);
  }

  void Sokol::Renderer::configure(const RenderConfig &config) {
    config_      = config;
    msaa_target_ = config.sample_count > 1
                     ? WGPU::create_msaa_target(wgpu_ctx_, window_->width(), window_->height(), config.sample_count)
                     : WGPU::Texture{};
  }

  void Sokol::Renderer::render(const RenderScene &scene) {
    if (!is_valid()) {
      return;
    }

    if (window_->width() == 0 || window_->height() == 0) {
      return;
    }

    update_targets();

    Maybe<WGPU::Texture> surface_tex = WGPU::get_surface_texture(surface_);
    if (!surface_tex) {
      return;
    }

    if (!surface_tex->view) {
      WGPU::release_texture(*surface_tex);
      return;
    }

    const PassConfig pass{
      .surface_texture_view = surface_tex->view,
      .msaa_target_view     = msaa_target_.view,
      .depth_target_view    = depth_target_.view,
      .clear_color          = config_.clear_color,
      .width                = window_->width(),
      .height               = window_->height(),
      .sample_count         = config_.sample_count,
    };

    begin_pass(sokol_ctx_, pass);
    for (const auto &[transform, mesh, material]: scene.objects) {
      const Resource<Graphics::Mesh>     msh = {.id = mesh.id, .version = mesh.version};
      const Resource<Graphics::Material> mat = {.id = material.id, .version = material.version};

      draw(sokol_ctx_, msh, mat, VSParams{.model = transform, .view = scene.view, .projection = scene.projection});
    }

    end_pass(sokol_ctx_);

    WGPU::present_surface(surface_);
    WGPU::release_texture(*surface_tex);
  }

  void Sokol::Renderer::update_targets() {
    const bool msaa = config_.sample_count > 1;

    WGPU::configure_surface(wgpu_ctx_, surface_, {.width = window_->width(), .height = window_->height()});
    surface_width_ = window_->width(), surface_height_ = window_->height();

    WGPU::release_texture(msaa_target_);
    WGPU::release_texture(depth_target_);

    msaa_target_ = msaa
                     ? WGPU::create_msaa_target(wgpu_ctx_, surface_width_, surface_height_, config_.sample_count)
                     : WGPU::Texture{};
    depth_target_ = WGPU::create_depth_target(wgpu_ctx_, surface_width_, surface_height_, config_.sample_count);
  }
}
