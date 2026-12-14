#pragma once

#include <cmath>

#include "common.hpp"
#include "math.hpp"

namespace Flock::Math {
  template<typename T>
  struct Mat4x4 {
    T m[4][4] = {};

    static Mat4x4 zero() { return {}; }

    static Mat4x4 identity() {
      Mat4x4 mat{};
      for (u8 i = 0; i < 4; i++) {
        mat.get(i, i) = 1;
      }

      return mat;
    }

    static Mat4x4 translation(T x, T y, T z) {
      Mat4x4 mat    = identity();
      mat.get(3, 0) = x;
      mat.get(3, 1) = y;
      mat.get(3, 2) = z;
      return mat;
    }

    static Mat4x4 scale(T x, T y, T z) {
      Mat4x4 mat    = identity();
      mat.get(0, 0) = x;
      mat.get(1, 1) = y;
      mat.get(2, 2) = z;
      return mat;
    }

    static Mat4x4 rotation(T x, T y, T z) { return rotation_y(y) * rotation_x(x) * rotation_z(z); }

    static Mat4x4 rotation_x(T angle_degrees) {
      Mat4x4 mat    = identity();
      T      rad    = angle_degrees * DEG_TO_RAD;
      mat.get(1, 1) = cosf(rad);
      mat.get(2, 2) = cosf(rad);
      mat.get(1, 2) = sinf(rad);
      mat.get(2, 1) = -sinf(rad);
      return mat;
    }

    static Mat4x4 rotation_y(T angle_degrees) {
      Mat4x4 mat    = identity();
      T      rad    = angle_degrees * DEG_TO_RAD;
      mat.get(0, 0) = cosf(rad);
      mat.get(2, 2) = cosf(rad);
      mat.get(0, 2) = -sinf(rad);
      mat.get(2, 0) = sinf(rad);
      return mat;
    }

    static Mat4x4 rotation_z(T angle_degrees) {
      Mat4x4 mat    = identity();
      T      rad    = angle_degrees * DEG_TO_RAD;
      mat.get(0, 0) = cosf(rad);
      mat.get(1, 1) = cosf(rad);
      mat.get(0, 1) = sinf(rad);
      mat.get(1, 0) = -sinf(rad);
      return mat;
    }

    static Mat4x4 orthographic(const T left, const T right, const T bottom, const T top, const T near, const T far) {
      Mat4x4 m    = Mat4x4::identity();
      m.get(0, 0) = 2.0 / (right - left);
      m.get(1, 1) = 2.0 / (top - bottom);
      m.get(2, 2) = 1.0 / (far - near);
      m.get(3, 0) = -((right + left) / (right - left));
      m.get(3, 1) = -((top + bottom) / (top - bottom));
      m.get(3, 2) = -(near / (far - near));
      return m;
    }

    static Mat4x4 orthographic(const T size, const T aspect_ratio, const T near, const T far) {
      return orthographic(-size * aspect_ratio, size * aspect_ratio, -size, size, near, far);
    }

    static Mat4x4 perspective(const T fov_degrees, const T aspect_ratio, const T near, const T far) {
      const T t   = 1.0 / tanf(fov_degrees * DEG_TO_RAD * 0.5);
      Mat4x4  m   = Mat4x4::zero();
      m.get(0, 0) = t / aspect_ratio;
      m.get(1, 1) = t;
      m.get(2, 2) = far / (far - near);
      m.get(3, 2) = -(far * near) / (far - near);
      m.get(2, 3) = 1.0;
      return m;
    }

    Mat4x4() = default;

    explicit Mat4x4(T array[16]) {
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          m[col][row] = array[col * 4 + row];
        }
      }
    }

    T &get(u8 row, u8 col) {
      ASSERT(row < 4, "Out of bounds access");
      ASSERT(col < 4, "Out of bounds access");
      return m[col][row];
    }

    const T &get(u8 row, u8 col) const {
      ASSERT(row < 4, "Out of bounds access");
      ASSERT(col < 4, "Out of bounds access");
      return m[col][row];
    }

    Mat4x4 &transpose() {
      Mat4x4 mat = *this;
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          get(row, col) = mat.get(col, row);
        }
      }

      return *this;
    }

    Mat4x4 transposed() const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(col, row);
        }
      }

      return mat;
    }

    T determinant_of(u8 row, u8 col) const {
      T sub[3][3] = {};

      u8 i = 0, sub_i = 0;
      while (i < 4) {
        if (i == col) {
          i++;
          continue;
        }

        u8 j = 0, sub_j = 0;
        while (j < 4) {
          if (j == row) {
            j++;
            continue;
          }

          sub[sub_i][sub_j] = get(j, i);

          sub_j++;
          j++;
        }

        sub_i++;
        i++;
      }

      T determinant = 0;
      determinant += sub[0][0] * (sub[1][1] * sub[2][2] - sub[1][2] * sub[2][1]);
      determinant -= sub[0][1] * (sub[1][0] * sub[2][2] - sub[1][2] * sub[2][0]);
      determinant += sub[0][2] * (sub[1][0] * sub[2][1] - sub[1][1] * sub[2][0]);
      return determinant;
    }

    T determinant() const {
      T deter = 0;

      deter += get(0, 0) * determinant_of(0, 0);
      deter -= get(0, 1) * determinant_of(0, 1);
      deter += get(0, 2) * determinant_of(0, 2);
      deter -= get(0, 3) * determinant_of(0, 3);

      return deter;
    }

    Mat4x4 adjugate() const {
      Mat4x4 adj{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          adj.get(row, col) = determinant_of(row, col);
        }
      }

      for (u8 i = 0; i < 4 * 4; i++) {
        u8  row  = i % 4;
        u8  col  = i / 4;
        i32 sign = col % 2 == 0 ? 1 : -1;
        sign *= i % 2 == 0 ? 1 : -1;

        adj.get(row, col) *= sign;
      }

      adj.transpose();
      return adj;
    }

    Mat4x4 inverse() const {
      T deter = determinant();
      if (deter == 0) {
        return identity();
      }

      return adjugate() * (1 / deter);
    }

    Mat4x4 operator+(const Mat4x4 &other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) + other.get(row, col);
        }
      }

      return mat;
    }

    Mat4x4 operator-(const Mat4x4 &other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) - other.get(row, col);
        }
      }

      return mat;
    }

    Mat4x4 operator*(const Mat4x4 &other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          for (u8 n = 0; n < 4; n++) {
            mat.get(row, col) += get(row, n) * other.get(n, col);
          }
        }
      }

      return mat;
    }

    Mat4x4 operator/(const Mat4x4 &other) const { return *this * other.inverse(); }

    Mat4x4 operator+(T other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) + other;
        }
      }

      return mat;
    }

    Mat4x4 operator-(T other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) - other;
        }
      }

      return mat;
    }

    Mat4x4 operator*(T other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) * other;
        }
      }

      return mat;
    }

    Mat4x4 operator/(T other) const {
      Mat4x4 mat{};
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          mat.get(row, col) = get(row, col) / other;
        }
      }

      return mat;
    }

    Mat4x4 &operator+=(const Mat4x4 &other) {
      *this = *this + other;
      return *this;
    }

    Mat4x4 &operator-=(const Mat4x4 &other) {
      *this = *this - other;
      return *this;
    }

    Mat4x4 &operator*=(const Mat4x4 &other) {
      *this = *this * other;
      return *this;
    }

    Mat4x4 &operator/=(const Mat4x4 &other) {
      *this = *this / other;
      return *this;
    }

    Mat4x4 &operator+=(T other) {
      *this = *this + other;
      return *this;
    }

    Mat4x4 &operator-=(T other) {
      *this = *this - other;
      return *this;
    }

    Mat4x4 &operator*=(T other) {
      *this = *this * other;
      return *this;
    }

    Mat4x4 &operator/=(T other) {
      *this = *this / other;
      return *this;
    }

    bool operator==(const Mat4x4 &other) const {
      for (u8 col = 0; col < 4; col++) {
        for (u8 row = 0; row < 4; row++) {
          if (get(row, col) != other.get(row, col)) {
            return false;
          }
        }
      }

      return true;
    }

    bool operator!=(const Mat4x4 &other) const { return !(*this == other); }
  };
} // namespace Flock::Math

namespace Flock {
  using Mat4x4f = Math::Mat4x4<f32>;
  using Mat4x4i = Math::Mat4x4<i32>;
  using Mat4x4u = Math::Mat4x4<u32>;
} // namespace Flock
