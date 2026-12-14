#pragma once

#include "collect/string.hpp"
#include "common.hpp"
#include "math/color.hpp"
#include "math/vec.hpp"

namespace Flock::Serial {
  class FLK_API Archive {
  public:
    virtual ~Archive() = default;

    virtual bool begin_object(const String &key)            = 0;
    virtual bool begin_array(const String &key, usize &len) = 0;
    virtual bool end_object()                               = 0;
    virtual bool end_array()                                = 0;

    virtual bool serialize(const String &key, i32 &value)      = 0;
    virtual bool serialize(const String &key, f32 &value)      = 0;
    virtual bool serialize(const String &key, String &value)   = 0;
    virtual bool serialize(const String &key, Vec2f &value)    = 0;
    virtual bool serialize(const String &key, Vec3f &value)    = 0;
    virtual bool serialize(const String &key, Vec4f &value)    = 0;
    virtual bool serialize(const String &key, Color3u8 &value) = 0;
    virtual bool serialize(const String &key, Color4u8 &value) = 0;
  };

  template<typename T>
    requires(std::is_same_v<T, i32> || std::is_same_v<T, f32> || std::is_same_v<T, Vec2f> || std::is_same_v<T, Vec3f> ||
             std::is_same_v<T, Vec4f> || std::is_same_v<T, Color3u8> || std::is_same_v<T, Color4u8>)
  bool serialize(Archive &archive, const String &key, T &value) {
    return archive.serialize(key, value);
  }
} // namespace Flock::Serial
