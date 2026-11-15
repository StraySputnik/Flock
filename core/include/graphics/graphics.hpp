#pragma once

#include "common.hpp"
#include "collect/array.hpp"
#include "collect/hash_map.hpp"
#include "collect/string.hpp"
#include "math/color.hpp"
#include "math/vector.hpp"

namespace Flock::Graphics {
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

  enum class FilterMode : u8 {
    Nearest,
    Linear,
  };

  enum class WrapMode : u8 {
    Repeat,
    Clamp,
    Mirror,
  };

  struct FLK_API Sampler {
    FilterMode min_filter    = FilterMode::Linear;
    FilterMode mag_filter    = FilterMode::Linear;
    FilterMode mipmap_filter = FilterMode::Linear;
    WrapMode   wrap_mode     = WrapMode::Repeat;
  };

  struct FLK_API Texture2D {
    String  image_path = {};
    Sampler sampler    = {};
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
    Tex2D,
  };

  class FLK_API Uniform {
    union {
      i32      i32_ = 0;
      f32      f32_;
      Vector2f vec2f_;
      Vector3f vec3f_;
      Vector4f vec4f_;
    };

    UniformType type_ = UniformType::I32;

  public:
    static Uniform from_i32(i32 value);
    static Uniform from_f32(f32 value);
    static Uniform from_vec2f(Vector2f value);
    static Uniform from_vec3f(Vector3f value);
    static Uniform from_vec4f(Vector4f value);

    [[nodiscard]] Maybe<i32>      get_i32() const;
    [[nodiscard]] Maybe<f32>      get_f32() const;
    [[nodiscard]] Maybe<Vector2f> get_vec2f() const;
    [[nodiscard]] Maybe<Vector3f> get_vec3f() const;
    [[nodiscard]] Maybe<Vector4f> get_vec4f() const;
  };

  struct FLK_API Shader {
    String source = "";
  };

  struct FLK_API Material {
    static constexpr usize TEX_COUNT   = 8;
    static constexpr u8    COLOR       = 0;
    static constexpr u8    ROUGHNESS   = 1;
    static constexpr u8    METALLIC    = 2;
    static constexpr u8    NORMAL      = -1;
    static constexpr u8    TEX0        = 4;
    static constexpr u8    TEX1        = 5;
    static constexpr u8    TEX2        = 6;
    static constexpr u8    TEX3        = 7;
    static constexpr u8    INVALID_TEX = TEX_COUNT;

    String                      shader_path = {};
    HashMap<String, Uniform>    uniforms    = {};
    Array<Texture2D, TEX_COUNT> textures    = {};

    Color4u8 color     = Color4u8::white();
    f32      roughness = 0.5f;
    f32      metallic  = 0.2f;

    FaceWinding face_winding  = FaceWinding::CCW;
    CullMode    cull_mode     = CullMode::BackFace;
    BlendMode   blend_mode    = BlendMode::SrcAlpha;
    CompareMode depth_compare = CompareMode::LEqual;
    bool        depth_write   = true;

    void     set_uniform(const String &name, const Uniform &value) { uniforms[name] = value; }
    Uniform *get_uniform(const String &name) { return uniforms.get(name); }
    void     remove_uniform(const String &name) { uniforms.remove(name); }

    Texture2D color_texture() {
      ASSERT(COLOR != INVALID_TEX, "Invalid texture");
      return textures[COLOR];
    }

    Texture2D roughness_texture() {
      ASSERT(ROUGHNESS != INVALID_TEX, "Invalid texture");
      return textures[ROUGHNESS];
    }

    Texture2D metallic_texture() {
      ASSERT(METALLIC != INVALID_TEX, "Invalid texture");
      return textures[METALLIC];
    }

    Texture2D normal_texture() {
      ASSERT(NORMAL != INVALID_TEX, "Invalid texture");
      return textures[NORMAL];
    }

    Texture2D texture(u8 num) {
      ASSERT(num < 4 && TEX0 + num != INVALID_TEX, "Invalid texture");
      return textures[TEX0 + num];
    }
  };
}

namespace Flock {
  using Graphics::Mesh;
  using Graphics::Image;
  using Graphics::Shader;
  using Graphics::Material;
}
