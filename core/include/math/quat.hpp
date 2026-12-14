// Code adapted from:
// https://github.com/MartinWeigel/Quaternion/blob/master/Quaternion.c
//
// Copyright 2018 Martin Weigel <mail@MartinWeigel.com>
//
// Permission to use, copy, modify, and/or distribute this software for any
// purpose with or without fee is hereby granted, provided that the above
// copyright notice and this permission notice appear in all copies.
//
// THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
// WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
// MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
// ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
// WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
// ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
// OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

#pragma once

#include <cmath>

#include "common.hpp"
#include "math.hpp"
#include "vec.hpp"

namespace Flock::Math {
  struct FLK_API Quat {
    f32 x = 0, y = 0, z = 0, w = 1;

    static Quat axis_angle(Vec3f axis, f32 angle_degrees) {
      Quat      quat{};
      const f32 cos_theta = cosf(angle_degrees * DEG_TO_RAD / 2.0f);
      const f32 sin_theta = sinf(angle_degrees * DEG_TO_RAD / 2.0f);

      quat.w = cos_theta;
      quat.x = sin_theta * axis.x;
      quat.y = sin_theta * axis.y;
      quat.z = sin_theta * axis.z;
      return quat;
    }

    // ZXY Rotation Order
    static Quat euler(Vec3f euler_angles_degrees) {
      auto [x, y, z] = euler_angles_degrees;
      return euler(x, y, z);
    }

    // ZXY Rotation Order
    static Quat euler(f32 x_degrees, f32 y_degrees, f32 z_degrees) {
      Quat quat{};

      f32 sx = sinf(x_degrees * DEG_TO_RAD);
      f32 cx = cosf(x_degrees * DEG_TO_RAD);
      f32 sy = sinf(y_degrees * DEG_TO_RAD);
      f32 cy = cosf(y_degrees * DEG_TO_RAD);
      f32 sz = sinf(z_degrees * DEG_TO_RAD);
      f32 cz = cosf(z_degrees * DEG_TO_RAD);

      quat.w = sqrtf(1.0 + cy * cz + cy * cx - sy * sz * sx + cz * cx) / 2.0f;
      f32 w4 = 4.0 * quat.w;
      quat.x = (cz * sx + cy * sx + sy * sz * cx) / w4;
      quat.y = (sy * cz + sy * cx + cy * sz * sx) / w4;
      quat.z = (-sy * sx + cy * sz * cx + sz) / w4;

      return quat;
    }

    Quat conjugate() const {
      Quat quat{};
      quat.x = -x;
      quat.y = -y;
      quat.z = -z;
      quat.w = w;
      return quat;
    }

    f32 magnitude() const { return sqrtf(sqr_magnitude()); }

    f32 sqr_magnitude() const { return x * x + y * y + z * z + w * w; }

    Quat normalized() const { return *this / magnitude(); }

    Quat &normalize() {
      *this /= magnitude();
      return *this;
    }

    Quat inverse() const { return conjugate() / sqr_magnitude(); }

    f32 dot(const Quat &other) const { return x * other.x + y * other.y + z * other.z + w * other.w; }

    Quat slerp(const Quat &other, f32 t) const {
      Quat      result;
      const f32 cos_half_theta = w * other.w + x * other.x + y * other.y + z * other.z;

      // if q1=q2 or qa=-q2 then theta = 0 and we can return qa
      if (fabs(cos_half_theta) >= 1.0) {
        return *this;
      }

      const f32 half_theta     = acosf(cos_half_theta);
      const f32 sin_half_theta = sqrtf(1.0f - cos_half_theta * cos_half_theta);
      // If theta = 180 degrees then result is not fully defined
      // We could rotate around any axis normal to q1 or q2
      if (fabsf(sin_half_theta) < EPSILON_32) {
        result.w = 0.5f * (w + other.w);
        result.x = 0.5f * (x + other.x);
        result.y = 0.5f * (y + other.y);
        result.z = 0.5f * (z + other.z);
      } else {
        // Default quaternion calculation
        const f32 a = sinf((1 - t) * half_theta) / sin_half_theta;
        const f32 b = sinf(t * half_theta) / sin_half_theta;

        result.w = w * a + other.w * b;
        result.x = x * a + other.x * b;
        result.y = y * a + other.y * b;
        result.z = z * a + other.z * b;
      }

      return result;
    }

    Vec3f euler_angles() const {
      // ZYX Rotation Order

      Vec3f     result{};
      const f32 test = x * y + z * w;
      if (test > 0.499) {
        // singularity at north pole
        result.z = 2.0f * atan2f(x, w);
        result.y = PI / 2.0f;
        result.x = 0.0f;

        return result * RAD_TO_DEG;
      }

      if (test < -0.499) {
        // singularity at south pole
        result.z = -2.0f * atan2f(x, w);
        result.y = -PI / 2.0f;
        result.x = 0.0f;

        return result * RAD_TO_DEG;
      }

      const f32 xx = x * x;
      const f32 yy = y * y;
      const f32 zz = z * z;

      result.z = atan2f(2 * y * w - 2 * x * z, 1 - 2 * yy - 2 * zz);
      result.y = asinf(2 * test);
      result.x = atan2f(2 * x * w - 2 * y * z, 1 - 2 * xx - 2 * zz);

      return result * RAD_TO_DEG;
    }

    Mat4x4f to_matrix() const {
      Mat4x4f mat = Mat4x4f::identity();

      const f32 ww = w * w;
      const f32 xx = x * x;
      const f32 yy = y * y;
      const f32 zz = z * z;

      // inv (inverse square length) is only required if quaternion is not already
      // normalised
      const f32 inv = 1 / (xx + yy + zz + ww);

      mat.get(0, 0) = (xx - yy - zz + ww) * inv; // since sqw + sqx + sqy + sqz =1/invs*invs
      mat.get(1, 1) = (-xx + yy - zz + ww) * inv;
      mat.get(2, 2) = (-xx - yy + zz + ww) * inv;

      f32 tmp1      = x * y;
      f32 tmp2      = z * w;
      mat.get(0, 1) = 2.0f * (tmp1 + tmp2) * inv;
      mat.get(1, 0) = 2.0f * (tmp1 - tmp2) * inv;

      tmp1          = x * z;
      tmp2          = y * w;
      mat.get(0, 2) = 2.0f * (tmp1 - tmp2) * inv;
      mat.get(2, 0) = 2.0f * (tmp1 + tmp2) * inv;
      tmp1          = y * z;
      tmp2          = x * w;
      mat.get(1, 2) = 2.0f * (tmp1 + tmp2) * inv;
      mat.get(2, 1) = 2.0f * (tmp1 - tmp2) * inv;

      return mat;
    }

    Quat operator+(const Quat &other) const {
      Quat quat{};
      quat.x = x + other.x;
      quat.y = y + other.y;
      quat.z = z + other.z;
      quat.w = w + other.w;
      return quat;
    }

    Quat operator-(const Quat &other) const {
      Quat quat{};
      quat.x = x - other.x;
      quat.y = y - other.y;
      quat.z = z - other.z;
      quat.w = w - other.w;
      return quat;
    }

    Quat operator*(const Quat &other) const {
      Quat quat{};
      quat.x = w * other.x + other.w * x + y * other.z - other.y * z;
      quat.y = w * other.y + other.w * y + z * other.x - other.z * x;
      quat.z = w * other.z + other.w * z + x * other.y - other.x * y;
      quat.w = w * other.w - x * other.x - y * other.y - z * other.z;
      return quat;
    }

    Quat operator/(const Quat &other) const { return *this * other.inverse(); }

    Quat operator*(f32 other) const {
      Quat quat{};
      quat.x = x * other;
      quat.y = y * other;
      quat.z = z * other;
      quat.w = w * other;
      return quat;
    }

    Quat operator/(f32 other) const {
      Quat quat{};
      quat.x = x / other;
      quat.y = y / other;
      quat.z = z / other;
      quat.w = w / other;
      return quat;
    }

    Quat &operator+=(const Quat &other) {
      *this = *this + other;
      return *this;
    }

    Quat &operator-=(const Quat &other) {
      *this = *this - other;
      return *this;
    }

    Quat &operator*=(const Quat &other) {
      *this = *this * other;
      return *this;
    }

    Quat &operator/=(const Quat &other) {
      *this = *this / other;
      return *this;
    }

    Quat &operator*=(f32 other) {
      *this = *this * other;
      return *this;
    }

    Quat &operator/=(f32 other) {
      *this = *this / other;
      return *this;
    }
  };

  template<typename T>
  Vec3<T> Vec3<T>::operator*(const Quat &q) const {
    Vec3      p{};
    const f32 ww = q.w * q.w;
    const f32 xx = q.x * q.x;
    const f32 yy = q.y * q.y;
    const f32 zz = q.z * q.z;
    const f32 wx = q.w * q.x;
    const f32 wy = q.w * q.y;
    const f32 wz = q.w * q.z;
    const f32 xy = q.x * q.y;
    const f32 yz = q.y * q.z;
    const f32 zx = q.x * q.z;

    p.x = ww * x + 2 * wy * z - 2 * wz * y + xx * x + 2 * xy * y + 2 * zx * z - zz * x - yy * x;
    p.y = 2 * xy * x + yy * y + 2 * yz * z + 2 * q.w * z * x - zz * y + ww * y - 2 * wx * z - xx * y;
    p.z = 2 * q.x * z * x + 2 * yz * y + zz * z - 2 * wy * x - yy * z + 2 * wx * y - xx * z + ww * z;

    return p;
  }

  template<typename T>
  Vec3<T> &Vec3<T>::operator*=(const Quat &quat) {
    *this = *this * quat;
    return *this;
  }
} // namespace Flock::Math

namespace Flock {
  using Math::Quat;
}
