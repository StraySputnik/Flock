#pragma once

#include "common.hpp"
#include "math/quaternion.hpp"
#include "math/vector.hpp"

namespace Flock::ECS {
  struct FLK_API Transform {
    Vector3f   position     = {};
    Quaternion rotation     = {};
    Vector3f   euler_angles = {};
    Vector3f   scale        = Vector3f::one();

    Matrix4f to_matrix() const {
      auto [tx, ty, tz] = position;
      auto [rx, ry, rz] = euler_angles;
      auto [sx, sy, sz] = scale;

      return rotation.to_matrix() *
             Matrix4f::rotation(rx, ry, rz) *
             Matrix4f::scale(sx, sy, sz) *
             Matrix4f::translation(tx, ty, tz);
    }

    Matrix4f to_view_matrix() const {
      auto [tx, ty, tz] = position;
      auto [rx, ry, rz] = euler_angles;
      auto [sx, sy, sz] = scale;

      return Matrix4f::translation(-tx, -ty, -tz) *
             Matrix4f::scale(1 / sx, 1 / sy, 1 / sz) *
             Matrix4f::rotation(-rx, -ry, -rz) *
             rotation.inverse().to_matrix();
    }
  };
}
