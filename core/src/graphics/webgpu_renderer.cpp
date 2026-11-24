#include "graphics/webgpu_renderer.hpp"

namespace Flock::Graphics {
  Maybe<WebGPURenderer> WebGPURenderer::create(Window &, AssetLoader &) {
    UNIMPLEMENTED;
  }

  RenderHandle<Mesh> WebGPURenderer::upload_mesh(const Mesh &) {
    UNIMPLEMENTED;
  }

  RenderHandle<Material> WebGPURenderer::upload_material(const Material &) {
    UNIMPLEMENTED;
  }

  void WebGPURenderer::unload_mesh(RenderHandle<Mesh> ) {
    UNIMPLEMENTED;
  }

  void WebGPURenderer::unload_material(RenderHandle<Material> ) {
    UNIMPLEMENTED;
  }

  void WebGPURenderer::render(const SceneGraph &) {
    UNIMPLEMENTED;
  }
}
