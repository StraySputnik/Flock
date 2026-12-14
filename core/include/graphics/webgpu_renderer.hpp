#pragma once

#include "common.hpp"
#include "graphics/graphics.hpp"
#include "graphics/webgpu/webgpu.hpp"
#include "platform/window.hpp"
#include "renderer.hpp"

namespace Flock::Graphics {
  class FLK_API WebGPURenderer : public Renderer {
    struct MeshStorage {
      WebGPU::Buffer  vertex;
      RendererVersion version = 0;
    };

    struct ShaderStorage {
      WebGPU::RenderPipeline pipeline;
      RendererVersion        version = 0;
    };

    struct TextureStorage {
      WebGPU::Texture texture;
      RendererVersion version = 0;
    };

    struct SamplerStorage {
      WebGPU::Sampler sampler;
      RendererVersion version = 0;
    };

    WebGPU::Surface surface_;
    BumpAllocator   frame_allocator_;

    RenderConfig        config_            = {};
    Vec<MeshStorage>    meshes_            = {};
    Vec<ShaderStorage>  shaders_           = {};
    Vec<TextureStorage> textures_          = {};
    Vec<SamplerStorage> samplers_          = {};
    Vec<RendererID>     mesh_free_list_    = {};
    Vec<RendererID>     shader_free_list_  = {};
    Vec<RendererID>     texture_free_list_ = {};
    Vec<RendererID>     sampler_free_list_ = {};
    f32                 aspect_ratio_      = 1.0f;

  public:
    static Maybe<WebGPURenderer> make(const Window &window, RenderConfig config);

    bool is_valid(RenderHandle<Mesh> handle);
    bool is_valid(RenderHandle<Shader> handle);
    bool is_valid(RenderHandle<Image> handle);
    bool is_valid(RenderHandle<Sampler> handle);

    RenderHandle<Mesh>    upload(const Mesh &mesh) override;
    RenderHandle<Shader>  upload(const String &source) override;
    RenderHandle<Image>   upload(const Image &image) override;
    RenderHandle<Sampler> upload(const Sampler &sampler) override;

    void unload(RenderHandle<Mesh> handle) override;
    void unload(RenderHandle<Shader> handle) override;
    void unload(RenderHandle<Image> handle) override;
    void unload(RenderHandle<Sampler> handle) override;

    void resize_viewport(u16 width, u16 height) override;
    void render(const SceneGraph &scene) override;

  private:
    WebGPU::Buffer make_camera_buf(const Camera &camera) const;
    WebGPU::Buffer make_material_buf(Color4u8 base_color, f32 metallic, f32 roughness, f32 normal_scale) const;
    WebGPU::Buffer make_object_buf(Mat4x4f model) const;
    WebGPU::Buffer make_light_buf(const Vec<Light> &lights, const AmbientLight &ambient) const;
    void           draw(WebGPU::RenderPass &pass, Vec<WebGPU::Buffer> &buf_vec, Vec<WebGPU::TextureView> &view_vec,
                        const RenderObject &object);

    WebGPURenderer(BumpAllocator &&alloc, WebGPU::Surface &&surf, RenderConfig cfg) :
        surface_(std::move(surf)), frame_allocator_(std::move(alloc)), config_(std::move(cfg)) {}
  };
} // namespace Flock::Graphics

namespace Flock {
  using Graphics::WebGPURenderer;
}
