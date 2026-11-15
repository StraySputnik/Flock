#pragma once

#include "common.hpp"
#include "wgpu.hpp"
#include "graphics/renderer.hpp"
#include "graphics/sokol/sokol.hpp"

namespace Flock::Graphics::Sokol {
  class FLK_API Renderer : public Flock::Renderer {
    inline static WGPU::Context wgpu_ctx_       = {};
    inline static Context       sokol_ctx_      = {};
    inline static usize         renderer_count_ = 0;

    Window *      window_       = nullptr;
    WGPU::Surface surface_      = {};
    WGPU::Texture msaa_target_  = {};
    WGPU::Texture depth_target_ = {};

    RenderConfig config_         = {};
    u32          surface_width_  = 0;
    u32          surface_height_ = 0;

  public:
    static Maybe<Renderer> create(Window &window, const RenderConfig &config = {});

    Renderer() = default;

    Renderer(const Renderer &other) = delete;
    Renderer(Renderer &&other) noexcept;

    Renderer &operator=(const Renderer &other) = delete;
    Renderer &operator=(Renderer &&other) noexcept;

    ~Renderer() override;

    void release();

    [[nodiscard]] bool is_valid() const;

    Maybe<RenderHandle<Graphics::Mesh>>     upload_mesh(const Graphics::Mesh &mesh) override;
    Maybe<RenderHandle<Graphics::Material>> upload_material(
      const Graphics::Material &material,
      const String &            shader_source,
      HashMap<String, Image *>  images
    ) override;

    void unload_mesh(RenderHandle<Graphics::Mesh> &mesh) override;
    void unload_material(RenderHandle<Graphics::Material> &material) override;

    void configure(const RenderConfig &config) override;
    void render(const RenderScene &scene) override;

  private:
    void update_targets();
  };
}
