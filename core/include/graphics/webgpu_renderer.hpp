#pragma once

#include "common.hpp"
#include "renderer.hpp"
#include "asset/loader.hpp"
#include "platform/window.hpp"

namespace Flock::Graphics {
  class FLK_API WebGPURenderer : public Renderer {
  public:
    static Maybe<WebGPURenderer> create(Window &window, AssetLoader &asset_loader);

    RenderHandle<Mesh>     upload_mesh(const Mesh &mesh) override;
    RenderHandle<Material> upload_material(const Material &material) override;
    void                   unload_mesh(RenderHandle<Mesh> mesh) override;
    void                   unload_material(RenderHandle<Material> material) override;
    void                   render(const SceneGraph &scene) override;
  };
}
