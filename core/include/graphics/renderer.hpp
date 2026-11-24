#pragma once

#include "common.hpp"
#include "graphics.hpp"
#include "math/color.hpp"

namespace Flock::Graphics {
  using RendererID = u32;

  template<typename T>
  struct FLK_API RenderHandle {
    RendererID id = 0;
  };

  struct FLK_API SceneObject {
    Matrix4f               transform = Matrix4f::identity();
    RenderHandle<Mesh>     mesh      = {};
    RenderHandle<Material> material  = {};
  };

  struct FLK_API SceneGraph {
    Color4u8         bg_color          = Color4u8::rgba(20, 20, 20, 255);
    Vec<SceneObject> opaque_queue      = {};
    Vec<SceneObject> transparent_queue = {};
    Vec<Light>       lights            = {};
    Matrix4f         view              = Matrix4f::identity();
    Matrix4f         projection        = Matrix4f::identity();
  };

  class FLK_API Renderer {
  public:
    virtual ~Renderer() = default;

    virtual RenderHandle<Mesh>     upload_mesh(const Mesh &mesh) = 0;
    virtual RenderHandle<Material> upload_material(const Material &material) = 0;
    virtual void                   unload_mesh(RenderHandle<Mesh> mesh) = 0;
    virtual void                   unload_material(RenderHandle<Material> material) = 0;
    virtual void                   render(const SceneGraph &scene) = 0;
  };
}
