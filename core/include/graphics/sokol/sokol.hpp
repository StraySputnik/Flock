#pragma once

#include "common.hpp"
#include "wgpu.hpp"
#include "collect/vec.hpp"
#include "graphics/graphics.hpp"

namespace Flock::Graphics::Sokol {
  using ResourceID = u32;

  static constexpr ResourceID INVALID_RESOURCE_ID = INVALID_32;
  static constexpr u32        INVALID_SOKOL_ID    = INVALID_32;

  template<typename T>
  struct FLK_API Resource {
    ResourceID id      = INVALID_RESOURCE_ID;
    u32        version = 0;
  };

  struct FLK_API Mesh {
    u32 vert_buf     = INVALID_SOKOL_ID;
    u32 norm_buf     = INVALID_SOKOL_ID;
    u32 texcoord_buf = INVALID_SOKOL_ID;
    u32 idx_buf      = INVALID_SOKOL_ID;
    u32 idx_count    = 0;
    u32 version      = 0;

    [[nodiscard]] bool is_valid() const {
      return (
        vert_buf != INVALID_SOKOL_ID &&
        norm_buf != INVALID_SOKOL_ID &&
        texcoord_buf != INVALID_SOKOL_ID &&
        idx_buf != INVALID_SOKOL_ID &&
        idx_count != 0
      );
    }
  };

  struct FLK_API Texture2D {
    u32 image   = INVALID_SOKOL_ID;
    u32 sampler = INVALID_SOKOL_ID;
    u32 version = 0;

    [[nodiscard]] bool is_valid() const {
      return image != INVALID_SOKOL_ID && sampler != INVALID_SOKOL_ID;
    }
  };

  struct FLK_API Material {
    Array<Resource<Graphics::Texture2D>, Graphics::Material::TEX_COUNT> textures = {};

    u32 pipeline = INVALID_SOKOL_ID;
    u32 shader   = INVALID_SOKOL_ID;
    u32 version  = 0;

    [[nodiscard]] bool is_valid() const {
      return pipeline != INVALID_SOKOL_ID && shader != INVALID_SOKOL_ID;
    }
  };

  struct FLK_API VSParams {
    Matrix4f model      = Matrix4f::identity();
    Matrix4f view       = Matrix4f::identity();
    Matrix4f projection = Matrix4f::identity();
  };

  struct FLK_API Context {
    WGPU::Context * wgpu_ctx             = nullptr;
    Vec<Material>   materials_           = {};
    Vec<Mesh>       meshes_              = {};
    Vec<Texture2D>  textures_            = {};
    Vec<ResourceID> materials_free_list_ = {};
    Vec<ResourceID> meshes_free_list_    = {};
    Vec<ResourceID> textures_free_list_  = {};
    u8              default_sample_count = 1;
  };

  struct FLK_API PassConfig {
    void *surface_texture_view = nullptr;
    void *msaa_target_view     = nullptr;
    void *depth_target_view    = nullptr;

    Color4u8 clear_color  = Color4u8::black();
    u16      width        = 0;
    u16      height       = 0;
    u8       sample_count = 1;
  };

  Maybe<Context> create_ctx(WGPU::Context &wgpu_ctx, u8 default_sample_count);
  void           release_ctx(Context &ctx);

  Maybe<Resource<Graphics::Material>> upload_material(
    Context &                 ctx,
    const Graphics::Material &material,
    const String &            shader_source,
    HashMap<String, Image *>  images
  );

  Maybe<Resource<Graphics::Mesh>>      upload_mesh(Context &ctx, const Graphics::Mesh &mesh);
  Maybe<Resource<Graphics::Texture2D>> upload_texture(Context &ctx, const Image &image, const Sampler &sampler);

  void unload_material(Context &ctx, Resource<Graphics::Material> &material);
  void unload_mesh(Context &ctx, Resource<Graphics::Mesh> &mesh);
  void unload_texture(Context &ctx, Resource<Graphics::Texture2D> &texture);

  void begin_pass(Context &ctx, PassConfig config);
  void draw(
    Context &                           ctx,
    Resource<Graphics::Mesh>            mesh,
    const Resource<Graphics::Material> &material,
    const VSParams &                    params = {}
  );
  bool end_pass(Context &ctx);
}
