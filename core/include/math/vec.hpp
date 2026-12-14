#pragma once

#include <cmath>

#include "collect/string.hpp"
#include "common.hpp"
#include "mat.hpp"

namespace Flock::Math {
  struct Quat;

  template<typename T>
  struct Vec2 {
    T x = 0, y = 0;

    Vec2() = default;

    Vec2(T x, T y) : x(x), y(y) {}

    static Vec2 zero() { return {}; }

    static Vec2 one() { return {1, 1}; }

    static Vec2 up() { return {0, 1}; }

    static Vec2 down() { return {0, -1}; }

    static Vec2 right() { return {1, 0}; }

    static Vec2 left() { return {-1, 0}; }

    static f32 distance(const Vec2 &lhs, const Vec2 &rhs) { return (rhs - lhs).magnitude(); }

    static T sqr_distance(const Vec2 &lhs, const Vec2 &rhs) { return (rhs - lhs).sqr_magnitude(); }

    f32 magnitude() const { return sqrt(sqr_magnitude()); }

    T sqr_magnitude() const { return x * x + y * y; }

    Vec2 &normalize() {
      auto mag = magnitude();
      x /= mag;
      y /= mag;
      return *this;
    }

    Vec2 normalized() const {
      auto mag = magnitude();
      return Vec2{
          x / mag,
          y / mag,
      };
    }

    T dot(const Vec2 &other) const { return x * other.x + y * other.y; }

    Vec2 operator-() const { return Vec2{-x, -y}; }

    Vec2 operator+(const Vec2 &other) const {
      return Vec2{
          x + other.x,
          y + other.y,
      };
    }

    Vec2 operator-(const Vec2 &other) const {
      return Vec2{
          x - other.x,
          y - other.y,
      };
    }

    Vec2 operator*(const Vec2 &other) const {
      return Vec2{
          x * other.x,
          y * other.y,
      };
    }

    Vec2 operator*(T other) const {
      return Vec2{
          x * other,
          y * other,
      };
    }

    Vec2 operator/(const Vec2 &other) const {
      return Vec2{
          x / other.x,
          y / other.y,
      };
    }

    Vec2 operator/(T other) const {
      return Vec2{
          x / other,
          y / other,
      };
    }

    Vec2 &operator+=(const Vec2 &other) {
      x += other.x;
      y += other.y;
      return *this;
    }

    Vec2 &operator-=(const Vec2 &other) {
      x -= other.x;
      y -= other.y;
      return *this;
    }

    Vec2 &operator*=(const Vec2 &other) {
      x *= other.x;
      y *= other.y;
      return *this;
    }

    Vec2 &operator*=(T other) {
      x *= other;
      y *= other;
      return *this;
    }

    Vec2 &operator/=(const Vec2 &other) {
      x /= other.x;
      y /= other.y;
      return *this;
    }

    Vec2 &operator/=(T other) {
      x /= other;
      y /= other;
      return *this;
    }

    bool operator==(const Vec2 &other) const { return x == other.x && y == other.y; }

    bool operator!=(const Vec2 &other) const { return !(*this == other); }
  };

  template<typename T>
  struct Vec3 {
    T x = 0, y = 0, z = 0;

    Vec3() = default;

    Vec3(T x, T y, T z) : x(x), y(y), z(z) {}

    static Vec3 zero() { return {}; }

    static Vec3 one() { return {1, 1, 1}; }

    static Vec3 up() { return {0, 1, 0}; }

    static Vec3 down() { return {0, -1, 0}; }

    static Vec3 right() { return {1, 0, 0}; }

    static Vec3 left() { return {-1, 0, 0}; }

    static Vec3 front() { return {0, 0, 1}; }

    static Vec3 back() { return {0, 0, -1}; }

    static f32 distance(const Vec3 &lhs, const Vec3 &rhs) { return (rhs - lhs).magnitude(); }

    static T sqr_distance(const Vec3 &lhs, const Vec3 &rhs) { return (rhs - lhs).sqr_magnitude(); }

    f32 magnitude() const { return sqrt(sqr_magnitude()); }

    T sqr_magnitude() const { return x * x + y * y + z * z; }

    Vec3 &normalize() {
      auto mag = magnitude();
      x /= mag;
      y /= mag;
      z /= mag;
      return *this;
    }

    Vec3 normalized() const {
      auto mag = magnitude();
      return Vec3{
          x / mag,
          y / mag,
          z / mag,
      };
    }

    T dot(const Vec3 &other) const { return x * other.x + y * other.y + z * other.z; }

    Vec3 cross(const Vec3 &other) const {
      return {y * other.z - z * other.y, z * other.x - x * other.z, x * other.y - y * other.x};
    }

    Vec3 operator-() const { return Vec3{-x, -y, -z}; }

    Vec3 operator+(const Vec3 &other) const {
      return Vec3{
          x + other.x,
          y + other.y,
          z + other.z,
      };
    }

    Vec3 operator-(const Vec3 &other) const {
      return Vec3{
          x - other.x,
          y - other.y,
          z - other.z,
      };
    }

    Vec3 operator*(const Vec3 &other) const {
      return Vec3{
          x * other.x,
          y * other.y,
          z * other.z,
      };
    }

    Vec3 operator*(T other) const {
      return Vec3{
          x * other,
          y * other,
          z * other,
      };
    }

    Vec3 operator*(const Mat4x4<T> &mat) const {
      Vec3 vec{};
      vec.x = vec.x * mat.get(0, 0) + y * mat.get(0, 1) + z * mat.get(0, 2) + 1 * mat.get(0, 3);
      vec.y = vec.x * mat.get(1, 0) + y * mat.get(1, 1) + z * mat.get(1, 2) + 1 * mat.get(1, 3);
      vec.z = vec.x * mat.get(2, 0) + y * mat.get(2, 1) + z * mat.get(2, 2) + 1 * mat.get(2, 3);
      return vec;
    }

    Vec3 operator/(const Vec3 &other) const {
      return Vec3{
          x / other.x,
          y / other.y,
          z / other.z,
      };
    }

    Vec3 operator/(T other) const {
      return Vec3{
          x / other,
          y / other,
          z / other,
      };
    }

    Vec3 &operator+=(const Vec3 &other) {
      x += other.x;
      y += other.y;
      z += other.z;
      return *this;
    }

    Vec3 &operator-=(const Vec3 &other) {
      x -= other.x;
      y -= other.y;
      z -= other.z;
      return *this;
    }

    Vec3 &operator*=(const Vec3 &other) {
      x *= other.x;
      y *= other.y;
      z *= other.z;
      return *this;
    }

    Vec3 &operator*=(T other) {
      x *= other;
      y *= other;
      z *= other;
      return *this;
    }

    Vec3 &operator*=(const Mat4x4<T> &mat) {
      *this = *this * mat;
      return *this;
    }

    Vec3 &operator/=(const Vec3 &other) {
      x /= other.x;
      y /= other.y;
      z /= other.z;
      return *this;
    }

    Vec3 &operator/=(T other) {
      x /= other;
      y /= other;
      z /= other;
      return *this;
    }

    Vec3  operator*(const Quat &q) const;
    Vec3 &operator*=(const Quat &quat);

    bool operator==(const Vec3 &other) const { return x == other.x && y == other.y && z == other.z; }

    bool operator!=(const Vec3 &other) const { return !(*this == other); }
  };

  template<typename T>
  struct Vec4 {
    T x = 0, y = 0, z = 0, w = 0;

    Vec4() = default;

    Vec4(T x, T y, T z, T w) : x(x), y(y), z(z), w(w) {}

    static Vec4 zero() { return {}; }

    static Vec4 one() { return {1, 1, 1, 1}; }

    static f32 distance(const Vec4 &lhs, const Vec4 &rhs) { return (rhs - lhs).magnitude(); }

    static T sqr_distance(const Vec4 &lhs, const Vec4 &rhs) { return (rhs - lhs).sqr_magnitude(); }

    f32 magnitude() const { return sqrt(sqr_magnitude()); }

    T sqr_magnitude() const { return x * x + y * y + z * z + w * w; }

    Vec4 &normalize() {
      auto mag = magnitude();
      x /= mag;
      y /= mag;
      z /= mag;
      w /= mag;
      return *this;
    }

    Vec4 normalized() const {
      auto mag = magnitude();
      return Vec4{
          x / mag,
          y / mag,
          z / mag,
          w / mag,
      };
    }

    T dot(const Vec4 &other) const { return x * other.x + y * other.y + z * other.z + w * other.w; }

    Vec4 operator-() const { return Vec4{-x, -y, -z, -w}; }

    Vec4 operator+(const Vec4 &other) const {
      return Vec4{
          x + other.x,
          y + other.y,
          z + other.z,
          w + other.w,
      };
    }

    Vec4 operator-(const Vec4 &other) const {
      return Vec4{
          x - other.x,
          y - other.y,
          z - other.z,
          w - other.w,
      };
    }

    Vec4 operator*(const Vec4 &other) const {
      return Vec4{
          x * other.x,
          y * other.y,
          z * other.z,
          w * other.w,
      };
    }

    Vec4 operator*(T other) const {
      return Vec4{
          x * other,
          y * other,
          z * other,
          w * other,
      };
    }

    Vec4 operator/(const Vec4 &other) const {
      return Vec4{
          x / other.x,
          y / other.y,
          z / other.z,
          w / other.w,
      };
    }

    Vec4 operator/(T other) const {
      return Vec4{
          x / other,
          y / other,
          z / other,
          w / other,
      };
    }

    Vec4 &operator+=(const Vec4 &other) {
      x += other.x;
      y += other.y;
      z += other.z;
      w += other.w;
      return *this;
    }

    Vec4 &operator-=(const Vec4 &other) {
      x -= other.x;
      y -= other.y;
      z -= other.z;
      w -= other.w;
      return *this;
    }

    Vec4 &operator*=(const Vec4 &other) {
      x *= other.x;
      y *= other.y;
      z *= other.z;
      w *= other.w;
      return *this;
    }

    Vec4 &operator*=(T other) {
      x *= other;
      y *= other;
      z *= other;
      w *= other;
      return *this;
    }

    Vec4 &operator/=(const Vec4 &other) {
      x /= other.x;
      y /= other.y;
      z /= other.z;
      w /= other.w;
      return *this;
    }

    Vec4 &operator/=(T other) {
      x /= other;
      y /= other;
      z /= other;
      w /= other;
      return *this;
    }

    Vec4 operator*(const Mat4x4<T> &mat) const {
      Vec4 vec{};
      vec.x = vec.x * mat.get(0, 0) + y * mat.get(0, 1) + z * mat.get(0, 2) + w * mat.get(0, 3);
      vec.y = vec.x * mat.get(1, 0) + y * mat.get(1, 1) + z * mat.get(1, 2) + w * mat.get(1, 3);
      vec.z = vec.x * mat.get(2, 0) + y * mat.get(2, 1) + z * mat.get(2, 2) + w * mat.get(2, 3);
      vec.w = vec.x * mat.get(3, 0) + y * mat.get(3, 1) + z * mat.get(3, 2) + w * mat.get(3, 3);
      return vec;
    }

    Vec4 &operator*=(const Mat4x4<T> &mat) {
      *this = *this * mat;
      return *this;
    }

    bool operator==(const Vec4 &other) const { return x == other.x && y == other.y && z == other.z && w == other.w; }

    bool operator!=(const Vec4 &other) const { return !(*this == other); }
  };
} // namespace Flock::Math

namespace Flock {
  using Vec2f = Math::Vec2<f32>;
  using Vec3f = Math::Vec3<f32>;
  using Vec4f = Math::Vec4<f32>;

  using Vec2i = Math::Vec2<i32>;
  using Vec3i = Math::Vec3<i32>;
  using Vec4i = Math::Vec4<i32>;

  using Vec2u = Math::Vec2<u32>;
  using Vec3u = Math::Vec3<u32>;
  using Vec4u = Math::Vec4<u32>;

  inline String to_string(Vec2f vec) {
    String string("(");
    string.push_str(to_string(vec.x));
    string.push_str(", ");
    string.push_str(to_string(vec.y));
    string.push_str(")");
    return string;
  }

  inline String to_string(Vec3f vec) {
    String string("(");
    string.push_str(to_string(vec.x));
    string.push_str(", ");
    string.push_str(to_string(vec.y));
    string.push_str(", ");
    string.push_str(to_string(vec.z));
    string.push_str(")");
    return string;
  }

  inline String to_string(Vec4f vec) {
    String string("(");
    string.push_str(to_string(vec.x));
    string.push_str(", ");
    string.push_str(to_string(vec.y));
    string.push_str(", ");
    string.push_str(to_string(vec.z));
    string.push_str(", ");
    string.push_str(to_string(vec.w));
    string.push_str(")");
    return string;
  }
} // namespace Flock
