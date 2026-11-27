#pragma once

#include "common.hpp"
#include "graphics.hpp"
#include "asset/loader.hpp"
#include "math/color.hpp"

namespace Flock::Graphics {
  using RendererID      = u32;
  using RendererVersion = u32;

  constexpr RendererID INVALID_RENDERER_ID = INVALID_32;

  template<typename T>
  struct FLK_API RenderHandle {
    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
  };

  struct FLK_API RenderCommand {
    RenderHandle<Mesh>    mesh              = {};
    RenderHandle<Shader>  shader            = {};
    Matrix4f              transform         = Matrix4f::identity();
    Color4u8              color             = Color4u8::white();
    f32                   roughness         = 0.5f;
    f32                   metallic          = 0.2f;
    RenderHandle<Texture> color_texture     = {};
    RenderHandle<Texture> roughness_texture = {};
    RenderHandle<Texture> metallic_texture  = {};
    RenderHandle<Texture> normal_texture    = {};
    RenderHandle<Texture> texture0          = {};
    RenderHandle<Texture> texture1          = {};
    RenderHandle<Texture> texture2          = {};
    RenderHandle<Texture> texture3          = {};
  };

  struct FLK_API RenderScene {
    Color4u8           bg_color          = Color4u8(5, 5, 5, 255);
    Vec<RenderCommand> opaque_queue      = {};
    Vec<RenderCommand> transparent_queue = {};
    Vec<Light>         lights            = {};
    Matrix4f           view              = Matrix4f::identity();
    Matrix4f           projection        = Matrix4f::identity();
  };

  struct FLK_API RendererConfig {
    bool v_sync            = false;
    u8   multisample_count = 4;
  };

  class FLK_API Renderer {
  public:
    virtual ~Renderer() = default;

    virtual RenderHandle<Mesh>    upload(const Mesh &mesh) = 0;
    virtual RenderHandle<Shader>  upload(const String &source) = 0;
    virtual RenderHandle<Texture> upload(const Image &image, Sampler sampler) = 0;

    virtual void unload(RenderHandle<Mesh> handle) = 0;
    virtual void unload(RenderHandle<Shader> handle) = 0;
    virtual void unload(RenderHandle<Texture> handle) = 0;

    virtual void resize_viewport(u16 width, u16 height) = 0;
    virtual void render(const RenderScene &scene) = 0;
  };

  class FLK_API ResourceCache {
    AssetLoader *loader_   = nullptr;
    Renderer *   renderer_ = nullptr;

    HashMap<AssetHandle<Mesh>, RenderHandle<Mesh>>     meshes_   = {};
    HashMap<AssetHandle<Shader>, RenderHandle<Shader>> shaders_  = {};
    HashMap<AssetHandle<Image>, RenderHandle<Texture>> textures_ = {};

  public:
    void set_loader(AssetLoader &loader);
    void set_renderer(Renderer &renderer);

    RenderHandle<Mesh>    resolve(AssetHandle<Mesh> handle);
    RenderHandle<Shader>  resolve(AssetHandle<Shader> handle);
    RenderHandle<Texture> resolve(AssetHandle<Image> handle);

    void collect();
  };
}
