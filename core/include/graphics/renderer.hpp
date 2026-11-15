#pragma once

#include "common.hpp"
#include "graphics.hpp"
#include "math/color.hpp"

namespace Flock::Graphics {
  using RendererID      = u32;
  using RendererVersion = u32;

  static constexpr RendererID INVALID_RENDERER_ID = INVALID_32;

  static constexpr u8 DEFAULT_SAMPLE_COUNT = 4;

  template<typename T>
  struct RenderHandle {
    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
  };

  struct FLK_API RenderConfig {
    Color4u8 clear_color  = Color4u8::rgba(20, 20, 20, 255);
    u8       sample_count = DEFAULT_SAMPLE_COUNT;
  };

  struct FLK_API RenderObject {
    Matrix4f               transform = Matrix4f::identity();
    RenderHandle<Mesh>     mesh      = {};
    RenderHandle<Material> material  = {};
  };

  struct FLK_API RenderScene {
    Vec<RenderObject> objects    = {};
    Matrix4f          view       = Matrix4f::identity();
    Matrix4f          projection = Matrix4f::orthographic(1.0f, -1.0f, 1.0f, -1.0f, 0.1f, 10.0f);
  };

  class FLK_API Renderer {
  public:
    virtual ~Renderer() = default;

    virtual Maybe<RenderHandle<Mesh>>     upload_mesh(const Mesh &mesh) = 0;
    virtual Maybe<RenderHandle<Material>> upload_material(
      const Material &         material,
      const String &           shader_source,
      HashMap<String, Image *> images
    ) = 0;

    virtual void unload_mesh(RenderHandle<Mesh> &mesh) = 0;
    virtual void unload_material(RenderHandle<Material> &material) = 0;

    virtual void configure(const RenderConfig &config) = 0;
    virtual void render(const RenderScene &scene) = 0;
  };
}

namespace Flock {
  using namespace Graphics;
}
