#include "graphics/graphics.hpp"

namespace Flock::Graphics {
  Uniform Uniform::from_i32(const i32 value) {
    Uniform uniform{};
    uniform.i32_  = value;
    uniform.type_ = UniformType::I32;
    return uniform;
  }

  Uniform Uniform::from_f32(const f32 value) {
    Uniform uniform{};
    uniform.f32_  = value;
    uniform.type_ = UniformType::F32;
    return uniform;
  }

  Uniform Uniform::from_vec2f(const Vector2f value) {
    Uniform uniform{};
    uniform.vec2f_ = value;
    uniform.type_  = UniformType::Vec2f;
    return uniform;
  }

  Uniform Uniform::from_vec3f(const Vector3f value) {
    Uniform uniform{};
    uniform.vec3f_ = value;
    uniform.type_  = UniformType::Vec3f;
    return uniform;
  }

  Uniform Uniform::from_vec4f(const Vector4f value) {
    Uniform uniform{};
    uniform.vec4f_ = value;
    uniform.type_  = UniformType::Vec4f;
    return uniform;
  }

  Maybe<i32> Uniform::get_i32() const {
    if (type_ == UniformType::I32) {
      return i32_;
    }

    return {};
  }

  Maybe<f32> Uniform::get_f32() const {
    if (type_ == UniformType::F32) {
      return f32_;
    }

    return {};
  }

  Maybe<Vector2f> Uniform::get_vec2f() const {
    if (type_ == UniformType::Vec2f) {
      return vec2f_;
    }

    return {};
  }

  Maybe<Vector3f> Uniform::get_vec3f() const {
    if (type_ == UniformType::Vec3f) {
      return vec3f_;
    }

    return {};
  }

  Maybe<Vector4f> Uniform::get_vec4f() const {
    if (type_ == UniformType::Vec4f) {
      return vec4f_;
    }

    return {};
  }
}
