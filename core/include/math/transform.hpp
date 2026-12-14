#pragma once

#include "common.hpp"
#include "quat.hpp"
#include "vec.hpp"

namespace Flock::Math {
  struct FLK_API Transform {
    Vec3f position = {};
    Quat  rotation = {};
    Vec3f scale    = Vec3f::one();

    Mat4x4f matrix() const {
      auto [tx, ty, tz] = position;
      auto [sx, sy, sz] = scale;

      return Mat4x4f::scale(sx, sy, sz) * rotation.to_matrix() * Mat4x4f::translation(tx, ty, tz);
    }

    Mat4x4f view_matrix() const {
      auto [tx, ty, tz] = position;
      auto [sx, sy, sz] = scale;

      return Mat4x4f::translation(-tx, -ty, -tz) * rotation.inverse().to_matrix() *
             Mat4x4f::scale(1 / sx, 1 / sy, 1 / sz);
    }
  };
} // namespace Flock::Math

namespace Flock {
  using Math::Transform;
}
