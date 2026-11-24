#pragma once

#include "common.hpp"
#include "asset/asset.hpp"
#include "collect/array.hpp"
#include "collect/string.hpp"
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

  enum class FaceWinding : u8 {
    CW,
    CCW,
  };

  enum class CullMode : u8 {
    None,
    BackFace,
    FrontFace,
  };

  enum class BlendMode : u8 {
    None,
    SrcAlpha,
    InvSrcAlpha,
    DestAlpha,
    InvDestAlpha,
  };

  enum class CompareMode: u8 {
    Always,
    Never,
    Less,
    LEqual,
    Greater,
    GEqual,
    Equal,
    NEqual,
  };

  enum class UniformType : u8 {
    I32,
    F32,
    Vec2f,
    Vec3f,
    Vec4f,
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

  struct FLK_API Shader {
    String source = "";
  };

  struct FLK_API Material {
    static constexpr usize TEX_COUNT   = 8;
    static constexpr u8    INVALID_TEX = TEX_COUNT;
    static constexpr u8    COLOR       = 0;
    static constexpr u8    ROUGHNESS   = 1;
    static constexpr u8    METALLIC    = 2;
    static constexpr u8    NORMAL      = INVALID_TEX;
    static constexpr u8    TEX0        = 4;
    static constexpr u8    TEX1        = 5;
    static constexpr u8    TEX2        = 6;
    static constexpr u8    TEX3        = 7;

    AssetHandle<Shader>         shader   = {};
    Array<Texture2D, TEX_COUNT> textures = {};

    Color4u8 color     = Color4u8::white();
    f32      roughness = 0.5f;
    f32      metallic  = 0.2f;

    FaceWinding face_winding  = FaceWinding::CCW;
    CullMode    cull_mode     = CullMode::BackFace;
    BlendMode   blend_mode    = BlendMode::SrcAlpha;
    CompareMode depth_compare = CompareMode::LEqual;
    bool        depth_write   = true;

    Texture2D color_texture() {
      ASSERT(COLOR < TEX_COUNT, "Invalid texture");
      return textures[COLOR];
    }

    Texture2D roughness_texture() {
      ASSERT(ROUGHNESS < TEX_COUNT, "Invalid texture");
      return textures[ROUGHNESS];
    }

    Texture2D metallic_texture() {
      ASSERT(METALLIC < TEX_COUNT, "Invalid texture");
      return textures[METALLIC];
    }

    Texture2D normal_texture() {
      ASSERT(NORMAL < TEX_COUNT, "Invalid texture");
      return textures[NORMAL];
    }

    Texture2D texture(u8 num) {
      ASSERT(num < TEX_COUNT, "Invalid texture");
      return textures[TEX0 + num];
    }
  };

  struct FLK_API Light {
    Vector3f position  = Vector3f::zero();
    Vector3f direction = Vector3f::zero();
    f32      intensity = 0.0f;
    f32      range     = 0.0f;
    f32      falloff   = 0.0f;
  };
}

namespace Flock {
  using Graphics::Mesh;
  using Graphics::Image;
  using Graphics::Shader;
  using Graphics::Material;
  using Graphics::Projection;
  using Graphics::Light;
}
