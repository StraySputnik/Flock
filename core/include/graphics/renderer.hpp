#pragma once

#include "asset/loader.hpp"
#include "common.hpp"
#include "graphics.hpp"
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

  struct FLK_API RenderObject {
    RenderHandle<Mesh>    mesh              = {};
    RenderHandle<Shader>  shader            = {};
    Mat4x4f               transform         = Mat4x4f::identity();
    Color4u8              color             = Color4u8::white();
    f32                   roughness         = 0.5f;
    f32                   metallic          = 0.2f;
    RenderHandle<Image>   color_texture     = {};
    RenderHandle<Image>   roughness_texture = {};
    RenderHandle<Image>   metallic_texture  = {};
    RenderHandle<Image>   normal_texture    = {};
    RenderHandle<Image>   texture0          = {};
    RenderHandle<Image>   texture1          = {};
    RenderHandle<Image>   texture2          = {};
    RenderHandle<Image>   texture3          = {};
    RenderHandle<Sampler> color_sampler     = {};
    RenderHandle<Sampler> roughness_sampler = {};
    RenderHandle<Sampler> metallic_sampler  = {};
    RenderHandle<Sampler> normal_sampler    = {};
    RenderHandle<Sampler> texture0_sampler  = {};
    RenderHandle<Sampler> texture1_sampler  = {};
    RenderHandle<Sampler> texture2_sampler  = {};
    RenderHandle<Sampler> texture3_sampler  = {};
  };

  enum class LightType {
    Direct,
    Point,
  };

  struct FLK_API Light {
    union {
      DirectLight direct = {};
      PointLight  point;
    };

    LightType type      = LightType::Direct;
    Transform transform = {};
  };

  struct FLK_API SceneGraph {
    Color4u8          background_color    = {5, 5, 5, 255};
    Vec<RenderObject> opaque_objects      = {};
    Vec<RenderObject> transparent_objects = {};
    Camera            camera              = {};
    Vec<Light>        lights              = {};
    AmbientLight      ambient_light       = {};
  };

  struct FLK_API RenderConfig {
    bool v_sync            = false;
    u8   multisample_count = 4;
  };

  class FLK_API Renderer {
  public:
    virtual ~Renderer() = default;

    virtual RenderHandle<Mesh>    upload(const Mesh &mesh)       = 0;
    virtual RenderHandle<Shader>  upload(const String &source)   = 0;
    virtual RenderHandle<Image>   upload(const Image &image)     = 0;
    virtual RenderHandle<Sampler> upload(const Sampler &sampler) = 0;

    virtual void unload(RenderHandle<Mesh> handle)    = 0;
    virtual void unload(RenderHandle<Shader> handle)  = 0;
    virtual void unload(RenderHandle<Image> handle)   = 0;
    virtual void unload(RenderHandle<Sampler> handle) = 0;

    virtual void resize_viewport(u16 width, u16 height) = 0;
    virtual void render(const SceneGraph &scene)        = 0;
  };

  class FLK_API RenderResourceCache {
    AssetLoader *loader_   = nullptr;
    Renderer    *renderer_ = nullptr;

    HashMap<AssetHandle<Mesh>, RenderHandle<Mesh>>     meshes_   = {};
    HashMap<AssetHandle<Shader>, RenderHandle<Shader>> shaders_  = {};
    HashMap<AssetHandle<Image>, RenderHandle<Image>>   images_   = {};
    HashMap<Sampler, RenderHandle<Sampler>>            samplers_ = {};

  public:
    void set_loader(AssetLoader &loader);
    void set_renderer(Renderer &renderer);

    RenderHandle<Mesh>    resolve(AssetHandle<Mesh> handle);
    RenderHandle<Shader>  resolve(AssetHandle<Shader> handle);
    RenderHandle<Image>   resolve(AssetHandle<Image> handle);
    RenderHandle<Sampler> resolve(Sampler sampler);

    void collect();
  };
} // namespace Flock::Graphics

namespace Flock {
  using Graphics::RenderConfig;
  using Graphics::Renderer;
  using Graphics::RendererID;
  using Graphics::RendererVersion;
  using Graphics::RenderHandle;
  using Graphics::RenderObject;
  using Graphics::RenderResourceCache;
  using Graphics::SceneGraph;
} // namespace Flock
