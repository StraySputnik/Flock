#pragma once

#include "common.hpp"
#include "renderer.hpp"
#include "graphics/webgpu/webgpu.hpp"
#include "platform/window.hpp"

namespace Flock::Graphics {
  class FLK_API WebGPURenderer : public Renderer {
    struct MeshStorage {
      WebGPU::Buffer  vertex;
      WebGPU::Buffer  index;
      RendererVersion version = 0;
    };

    struct ShaderStorage {
      WebGPU::RenderPipeline pipeline;
      RendererVersion        version = 0;
    };

    struct TextureStorage {
      WebGPU::Texture2D texture;
      WebGPU::Sampler   sampler;
      RendererVersion   version = 0;
    };

    WebGPU::Surface surface_;
    BumpAllocator   frame_allocator_;
    WebGPU::Buffer  vs_uniform_buf_;
    WebGPU::Buffer  fs_uniform_buf_;

    RendererConfig      config_            = {};
    Vec<MeshStorage>    meshes_            = {};
    Vec<ShaderStorage>  shaders_           = {};
    Vec<TextureStorage> textures_          = {};
    Vec<RendererID>     mesh_free_list_    = {};
    Vec<RendererID>     shader_free_list_  = {};
    Vec<RendererID>     texture_free_list_ = {};

  public:
    static Maybe<WebGPURenderer> make(const Window &window, RendererConfig config);

    bool is_valid(RenderHandle<Mesh> handle);
    bool is_valid(RenderHandle<Shader> handle);
    bool is_valid(RenderHandle<Texture> handle);

    RenderHandle<Mesh>    upload(const Mesh &mesh) override;
    RenderHandle<Shader>  upload(const String &source) override;
    RenderHandle<Texture> upload(const Image &image, Sampler sampler) override;

    void unload(RenderHandle<Mesh> handle) override;
    void unload(RenderHandle<Shader> handle) override;
    void unload(RenderHandle<Texture> handle) override;

    void resize_viewport(u16 width, u16 height) override;
    void render(const RenderScene &scene) override;

  private:
    WebGPURenderer(
      BumpAllocator &&alloc, WebGPU::Surface &&surf, WebGPU::Buffer &&vs, WebGPU::Buffer &&fs, RendererConfig cfg
    ) : surface_(std::move(surf)), frame_allocator_(std::move(alloc)), vs_uniform_buf_(std::move(vs)),
        fs_uniform_buf_(std::move(fs)), config_(std::move(cfg)) {
    }
  };
}
