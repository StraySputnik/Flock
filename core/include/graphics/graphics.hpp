#pragma once

#include "common.hpp"
#include "asset/asset.hpp"
#include "math/color.hpp"
#include "math/transform.hpp"
#include "math/vector.hpp"

namespace Flock::Graphics {
  enum class FilterMode : u8 {
    Nearest,
    Linear,
  };

  enum class WrapMode : u8 {
    Repeat,
    Clamp,
    Mirror,
  };

  enum class FLK_API Projection {
    Orthographic,
    Perspective,
  };

  struct FLK_API Mesh {
    Vec<Vector3f> vertices   = {};
    Vec<Vector3f> normals    = {};
    Vec<Vector2f> tex_coords = {};
    Vec<u32>      indices    = {};
  };

  struct FLK_API Image {
    Vec<Color4u8> pixels = {}; // Left-to-right Top-to-bottom
    u32           width  = 0;
    u32           height = 0;

    Color4u8 &get_pixel(u32 x, u32 y) {
      return pixels[y * width + x];
    }

    const Color4u8 &get_pixel(u32 x, u32 y) const {
      return pixels[y * width + x];
    }

    Image generate_mipmap(u8 level) const;
  };

  struct FLK_API Sampler {
    FilterMode min_filter    = FilterMode::Linear;
    FilterMode mag_filter    = FilterMode::Linear;
    FilterMode mipmap_filter = FilterMode::Linear;
    WrapMode   wrap_mode     = WrapMode::Repeat;

    bool operator==(const Sampler &other) const;
    bool operator!=(const Sampler &other) const;
  };

  struct FLK_API Texture2D {
    AssetHandle<Image> image   = {};
    Sampler            sampler = {};
  };

  using Texture = Texture2D;

  struct FLK_API Shader {
    String source = {};
  };

  struct FLK_API Material {
    AssetHandle<Shader> shader            = {};
    Color4u8            color             = Color4u8::white();
    f32                 roughness         = 0.5f;
    f32                 metallic          = 0.2f;
    Maybe<Texture>      color_texture     = {};
    Maybe<Texture>      roughness_texture = {};
    Maybe<Texture>      metallic_texture  = {};
    Maybe<Texture>      normal_texture    = {};
    Maybe<Texture>      texture0          = {};
    Maybe<Texture>      texture1          = {};
    Maybe<Texture>      texture2          = {};
    Maybe<Texture>      texture3          = {};
  };

  struct FLK_API PointLight {
    Vector3f position  = {};
    Color3u8 color     = Color3u8::white();
    f32      intensity = 1.0f;
    f32      range     = 1.0f;
    f32      falloff   = 1.0f;
  };

  struct FLK_API DirectLight {
    Vector3f position  = {};
    Vector3f direction = {};
    Color3u8 color     = Color3u8::white();
    f32      intensity = 1.0f;
    f32      range     = 1.0f;
  };

  struct FLK_API AmbientLight {
    Color3u8 color     = Color3u8(25, 25, 25);
    f32      intensity = 1.0f;
  };

  struct FLK_API Camera {
    Transform  transform  = {};
    Projection projection = Projection::Perspective;
    f32        near       = 0.1f;
    f32        far        = 100.0f;

    union {
      f32 size;
      f32 fov_y = 60.0f;
    };

    Matrix4f view_matrix() const {
      return transform.view_matrix();
    }

    Matrix4f projection_matrix(f32 aspect_ratio) const {
      if (projection == Projection::Perspective) {
        return Matrix4f::perspective(fov_y, aspect_ratio, near, far);
      }

      return Matrix4f::orthographic(size, aspect_ratio, near, far);
    }
  };

  struct FLK_API MeshRenderer {
    AssetHandle<Mesh>     mesh     = {};
    AssetHandle<Material> material = {};
  };
}

namespace Flock {
  using Graphics::Mesh;
  using Graphics::Image;
  using Graphics::Texture2D;
  using Graphics::Texture;
  using Graphics::Shader;
  using Graphics::Material;
  using Graphics::Projection;
  using Graphics::PointLight;
  using Graphics::DirectLight;
  using Graphics::AmbientLight;
  using Graphics::Camera;
  using Graphics::MeshRenderer;
}
