#pragma once

#include "common.hpp"
#include "quaternion.hpp"
#include "vector.hpp"

namespace Flock::Math {
  struct FLK_API Transform {
    Vector3f   position = {};
    Quaternion rotation = {};
    Vector3f   scale    = Vector3f::one();

    Matrix4f matrix() const {
      auto [tx, ty, tz] = position;
      auto [sx, sy, sz] = scale;

      return Matrix4f::scale(sx, sy, sz) *
             rotation.to_matrix() *
             Matrix4f::translation(tx, ty, tz);
    }

    Matrix4f view_matrix() const {
      auto [tx, ty, tz] = position;
      auto [sx, sy, sz] = scale;

      return Matrix4f::translation(-tx, -ty, -tz) *
             rotation.inverse().to_matrix() *
             Matrix4f::scale(1 / sx, 1 / sy, 1 / sz);
    }
  };
}

namespace Flock {
  using Math::Transform;
}
