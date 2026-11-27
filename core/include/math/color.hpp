#pragma once

#include "vector.hpp"

namespace Flock::Math {
  struct Color3u8 {
    u8 r = 0, g = 0, b = 0;

    Color3u8() = default;

    Color3u8(u8 r, u8 g, u8 b) : r(r), g(g), b(b) {
    }

    static Color3u8 white() {
      return {255, 255, 255};
    }

    static Color3u8 red() {
      return {255, 0, 0};
    }

    static Color3u8 green() {
      return {0, 255, 0};
    }

    static Color3u8 blue() {
      return {0, 0, 255};
    }

    static Color3u8 yellow() {
      return {255, 255, 0};
    }

    static Color3u8 cyan() {
      return {0, 255, 255};
    }

    static Color3u8 purple() {
      return {255, 0, 255};
    }

    static Color3u8 black() {
      return {};
    }

    static Color3u8 lerp(Color3u8 lhs, Color3u8 rhs, f32 value) {
      if (value > 1.0f) {
        value = 1.0f;
      }
      if (value < 0.0f) {
        value = 0.0f;
      }

      return {
        clamp_to_u8((1.0f - value) * lhs.r + value * rhs.r),
        clamp_to_u8((1.0f - value) * lhs.g + value * rhs.g),
        clamp_to_u8((1.0f - value) * lhs.b + value * rhs.b),
      };
    }

    Vector3f normalized() const {
      return {
        static_cast<f32>(r) / 255.0f,
        static_cast<f32>(g) / 255.0f,
        static_cast<f32>(b) / 255.0f,
      };
    }

    Color3u8 operator+(const Color3u8 &other) const {
      return {
        clamp_to_u8(r + other.r),
        clamp_to_u8(g + other.g),
        clamp_to_u8(b + other.b),
      };
    }

    Color3u8 operator-(const Color3u8 &other) const {
      return {
        clamp_to_u8(r - other.r),
        clamp_to_u8(g - other.g),
        clamp_to_u8(b - other.b),
      };
    }

    Color3u8 operator*(const Color3u8 &other) const {
      return {
        clamp_to_u8(r * other.r),
        clamp_to_u8(g * other.g),
        clamp_to_u8(b * other.b),
      };
    }

    Color3u8 operator/(const Color3u8 &other) const {
      return {
        clamp_to_u8(r / other.r),
        clamp_to_u8(g / other.g),
        clamp_to_u8(b / other.b),
      };
    }

    Color3u8 operator*(u8 other) const {
      return {
        clamp_to_u8(r * other),
        clamp_to_u8(g * other),
        clamp_to_u8(b * other),
      };
    }

    Color3u8 operator/(u8 other) const {
      return {
        clamp_to_u8(r / other),
        clamp_to_u8(g / other),
        clamp_to_u8(b / other),
      };
    }

    Color3u8 &operator+=(const Color3u8 &other) {
      r = clamp_to_u8(r + other.r);
      g = clamp_to_u8(g + other.g);
      b = clamp_to_u8(b + other.b);
      return *this;
    }

    Color3u8 &operator-=(const Color3u8 &other) {
      r = clamp_to_u8(r - other.r);
      g = clamp_to_u8(g - other.g);
      b = clamp_to_u8(b - other.b);
      return *this;
    }

    Color3u8 &operator*=(const Color3u8 &other) {
      r = clamp_to_u8(r * other.r);
      g = clamp_to_u8(g * other.g);
      b = clamp_to_u8(b * other.b);
      return *this;
    }

    Color3u8 &operator*=(u8 other) {
      r = clamp_to_u8(r * other);
      g = clamp_to_u8(g * other);
      b = clamp_to_u8(b * other);
      return *this;
    }

    Color3u8 &operator/=(const Color3u8 &other) {
      r = clamp_to_u8(r / other.r);
      g = clamp_to_u8(g / other.g);
      b = clamp_to_u8(b / other.b);
      return *this;
    }

    Color3u8 &operator/=(u8 other) {
      r = clamp_to_u8(r / other);
      g = clamp_to_u8(g / other);
      b = clamp_to_u8(b / other);
      return *this;
    }

    bool operator==(const Color3u8 &other) const {
      return r == other.r && g == other.g && b == other.b;
    }

    bool operator!=(const Color3u8 &other) const {
      return !(*this == other);
    }
  };

  struct Color4u8 {
    u8 r = 0, g = 0, b = 0, a = 255;

    Color4u8() = default;

    Color4u8(u8 r, u8 g, u8 b, u8 a) : r(r), g(g), b(b), a(a) {
    }

    static Color4u8 black() {
      return {};
    }

    static Color4u8 white() {
      return {255, 255, 255, 255};
    }

    static Color4u8 transparent() {
      return {0, 0, 0, 0};
    }

    static Color4u8 red() {
      return {255, 0, 0, 255};
    }

    static Color4u8 green() {
      return {0, 255, 0, 255};
    }

    static Color4u8 blue() {
      return {0, 0, 255, 255};
    }

    static Color4u8 yellow() {
      return {255, 255, 0, 255};
    }

    static Color4u8 cyan() {
      return {0, 255, 255, 255};
    }

    static Color4u8 purple() {
      return {255, 0, 255, 255};
    }

    static Color4u8 lerp(Color4u8 lhs, Color4u8 rhs, f32 value) {
      if (value > 1.0f) {
        value = 1.0f;
      }
      if (value < 0.0f) {
        value = 0.0f;
      }

      return {
        clamp_to_u8((1.0f - value) * lhs.r + value * rhs.r),
        clamp_to_u8((1.0f - value) * lhs.g + value * rhs.g),
        clamp_to_u8((1.0f - value) * lhs.b + value * rhs.b),
        clamp_to_u8((1.0f - value) * lhs.a + value * rhs.a),
      };
    }

    Vector4f normalized() const {
      return {
        static_cast<f32>(r) / 255.0f,
        static_cast<f32>(g) / 255.0f,
        static_cast<f32>(b) / 255.0f,
        static_cast<f32>(a) / 255.0f,
      };
    }

    Color4u8 operator+(const Color4u8 &other) const {
      return Color4u8{
        clamp_to_u8(r + other.r),
        clamp_to_u8(g + other.g),
        clamp_to_u8(b + other.b),
        clamp_to_u8(a + other.a),
      };
    }

    Color4u8 operator-(const Color4u8 &other) const {
      return Color4u8{
        clamp_to_u8(r - other.r),
        clamp_to_u8(g - other.g),
        clamp_to_u8(b - other.b),
        clamp_to_u8(a - other.a),
      };
    }

    Color4u8 operator*(const Color4u8 &other) const {
      return Color4u8{
        clamp_to_u8(r * other.r),
        clamp_to_u8(g * other.g),
        clamp_to_u8(b * other.b),
        clamp_to_u8(a * other.a),
      };
    }

    Color4u8 operator/(const Color4u8 &other) const {
      return Color4u8{
        clamp_to_u8(r / other.r),
        clamp_to_u8(g / other.g),
        clamp_to_u8(b / other.b),
        clamp_to_u8(a / other.a),
      };
    }

    Color4u8 operator*(u8 other) const {
      return Color4u8{
        clamp_to_u8(r * other),
        clamp_to_u8(g * other),
        clamp_to_u8(b * other),
        clamp_to_u8(a * other),
      };
    }

    Color4u8 operator/(u8 other) const {
      return Color4u8{
        clamp_to_u8(r / other),
        clamp_to_u8(g / other),
        clamp_to_u8(b / other),
        clamp_to_u8(a / other),
      };
    }

    Color4u8 &operator+=(const Color4u8 &other) {
      r = clamp_to_u8(r + other.r);
      g = clamp_to_u8(g + other.g);
      b = clamp_to_u8(b + other.b);
      a = clamp_to_u8(a + other.a);
      return *this;
    }

    Color4u8 &operator-=(const Color4u8 &other) {
      r = clamp_to_u8(r - other.r);
      g = clamp_to_u8(g - other.g);
      b = clamp_to_u8(b - other.b);
      a = clamp_to_u8(a - other.a);
      return *this;
    }

    Color4u8 &operator*=(const Color4u8 &other) {
      r = clamp_to_u8(r * other.r);
      g = clamp_to_u8(g * other.g);
      b = clamp_to_u8(b * other.b);
      a = clamp_to_u8(a * other.a);
      return *this;
    }

    Color4u8 &operator*=(u8 other) {
      r = clamp_to_u8(r * other);
      g = clamp_to_u8(g * other);
      b = clamp_to_u8(b * other);
      a = clamp_to_u8(a * other);
      return *this;
    }

    Color4u8 &operator/=(const Color4u8 &other) {
      r = clamp_to_u8(r / other.r);
      g = clamp_to_u8(g / other.g);
      b = clamp_to_u8(b / other.b);
      a = clamp_to_u8(a / other.a);
      return *this;
    }

    Color4u8 &operator/=(u8 other) {
      r = clamp_to_u8(r / other);
      g = clamp_to_u8(g / other);
      b = clamp_to_u8(b / other);
      a = clamp_to_u8(a / other);
      return *this;
    }

    bool operator==(const Color4u8 &other) const {
      return r == other.r && g == other.g && b == other.b && a == other.a;
    }

    bool operator!=(const Color4u8 &other) const {
      return !(*this == other);
    }
  };
}

namespace Flock {
  using Math::Color3u8;
  using Math::Color4u8;
}
