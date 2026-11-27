#pragma once

#include "common.hpp"
#include "asset/asset.hpp"
#include "math/color.hpp"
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
    AssetHandle<Shader>       shader            = {};
    Color4u8                  color             = Color4u8::white();
    f32                       roughness         = 0.5f;
    f32                       metallic          = 0.2f;
    Maybe<AssetHandle<Image>> color_texture     = {};
    Maybe<AssetHandle<Image>> roughness_texture = {};
    Maybe<AssetHandle<Image>> metallic_texture  = {};
    Maybe<AssetHandle<Image>> normal_texture    = {};
    Maybe<AssetHandle<Image>> texture0          = {};
    Maybe<AssetHandle<Image>> texture1          = {};
    Maybe<AssetHandle<Image>> texture2          = {};
    Maybe<AssetHandle<Image>> texture3          = {};
  };

  struct FLK_API Light {
    Vector3f position  = Vector3f::zero();
    f32      intensity = 0.0f;
    f32      range     = 0.0f;
    f32      falloff   = 0.0f;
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
  using Graphics::Light;
}
