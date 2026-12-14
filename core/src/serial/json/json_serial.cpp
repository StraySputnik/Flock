#include "serial/json/json_serial.hpp"

namespace Flock::Serial::JSON {
  // TODO: Better error-handling and error logs

  Serializer::Serializer(Flock::JSON::Object &json) {
    objects_.push(&json);
    is_array_vec_.push(false);
  }

  bool Serializer::begin_object(const String &key) {
    if (*is_array_vec_.last()) {
      (*arrays_.last())->push(Flock::JSON::Value::make_object());
      objects_.push((*arrays_.last())->last()->as_object());
    } else {
      (**objects_.last())[key] = Flock::JSON::Value::make_object();
      objects_.push((**objects_.last())[key].as_object());
    }

    is_array_vec_.push(false);
    return true;
  }

  bool Serializer::begin_array(const String &key, usize &) {
    if (*is_array_vec_.last()) {
      (*arrays_.last())->push(Flock::JSON::Value::make_array());
      arrays_.push((*arrays_.last())->last()->as_array());
    } else {
      (**objects_.last())[key] = Flock::JSON::Value::make_array();
      arrays_.push((**objects_.last())[key].as_array());
    }

    is_array_vec_.push(true);
    return true;
  }

  bool Serializer::end_object() {
    if (!objects_.last()) {
      return false;
    }

    if (*is_array_vec_.last()) {
      return false;
    }

    objects_.pop();
    is_array_vec_.pop();
    return true;
  }

  bool Serializer::end_array() {
    if (!arrays_.last()) {
      return false;
    }

    if (!*is_array_vec_.last()) {
      return false;
    }

    arrays_.pop();
    is_array_vec_.pop();
    return true;
  }

  bool Serializer::serialize(const String &key, i32 &value) {
    return serialize_impl(key, Flock::JSON::Value::make_int(value));
  }

  bool Serializer::serialize(const String &key, f32 &value) {
    return serialize_impl(key, Flock::JSON::Value::make_float(value));
  }

  bool Serializer::serialize(const String &key, String &value) {
    return serialize_impl(key, Flock::JSON::Value::make_string(value));
  }

  bool Serializer::serialize(const String &key, Vec2f &value) {
    begin_object(key);
    serialize(String("x"), value.x);
    serialize(String("y"), value.y);
    end_object();
    return true;
  }

  bool Serializer::serialize(const String &key, Vec3f &value) {
    begin_object(key);
    serialize(String("x"), value.x);
    serialize(String("y"), value.y);
    serialize(String("z"), value.z);
    end_object();
    return true;
  }

  bool Serializer::serialize(const String &key, Vec4f &value) {
    begin_object(key);
    serialize(String("x"), value.x);
    serialize(String("y"), value.y);
    serialize(String("z"), value.z);
    serialize(String("w"), value.w);
    end_object();
    return true;
  }

  bool Serializer::serialize(const String &key, Color3u8 &value) {
    begin_object(key);
    serialize(String("r"), *(i32 *) &value.r);
    serialize(String("g"), *(i32 *) &value.g);
    serialize(String("b"), *(i32 *) &value.b);
    end_object();
    return true;
  }

  bool Serializer::serialize(const String &key, Color4u8 &value) {
    begin_object(key);
    serialize(String("r"), *(i32 *) &value.r);
    serialize(String("g"), *(i32 *) &value.g);
    serialize(String("b"), *(i32 *) &value.b);
    serialize(String("a"), *(i32 *) &value.a);
    end_object();
    return true;
  }

  bool Serializer::serialize_impl(const String &key, const Flock::JSON::Value &value) {
    if (*is_array_vec_.last()) {
      Flock::JSON::Array &array = **arrays_.last();
      array.push(value);
    } else {
      Flock::JSON::Object &obj = **objects_.last();
      obj[key]                 = value;
    }

    return true;
  }

  Deserializer::Deserializer(const Flock::JSON::Object &json) {
    root_ = json;
    objects_.push(&root_);
    is_array_vec_.push(false);
  }

  bool Deserializer::begin_object(const String &key) {
    if (*is_array_vec_.last()) {
      if ((*arrays_.last())->is_empty() || !(*arrays_.last())->last()->as_object()) {
        return false;
      }

      objects_.push((*arrays_.last())->last()->as_object());
      (*arrays_.last())->pop();
    } else {
      if (!(*objects_.last())->has(key) || !(*objects_.last())->get(key)->as_object()) {
        return false;
      }

      objects_.push((*objects_.last())->get(key)->as_object());
    }

    is_array_vec_.push(false);
    return true;
  }

  bool Deserializer::begin_array(const String &key, usize &len) {
    if (*is_array_vec_.last()) {
      if ((*arrays_.last())->is_empty() || !(*arrays_.last())->last()->as_array()) {
        return false;
      }

      arrays_.push((*arrays_.last())->last()->as_array());
      (*arrays_.last())->pop();
    } else {
      if (!(*objects_.last())->has(key) || !(*objects_.last())->get(key)->as_array()) {
        return false;
      }

      arrays_.push((*objects_.last())->get(key)->as_array());
    }

    is_array_vec_.push(true);
    len = (*arrays_.last())->len();
    return true;
  }

  bool Deserializer::end_object() {
    if (!objects_.last()) {
      return false;
    }

    if (*is_array_vec_.last()) {
      return false;
    }

    objects_.pop();
    is_array_vec_.pop();
    return true;
  }

  bool Deserializer::end_array() {
    if (!arrays_.last()) {
      return false;
    }

    if (!*is_array_vec_.last()) {
      return false;
    }

    arrays_.pop();
    is_array_vec_.pop();
    return true;
  }

  bool Deserializer::serialize(const String &key, i32 &value) {
    if (*is_array_vec_.last()) {
      if ((*arrays_.last())->is_empty()) {
        return false;
      }

      value = *(*arrays_.last())->pop()->as_integer();
    } else {
      if (!(*objects_.last())->has(key)) {
        return false;
      }

      value = *(*objects_.last())->get(key)->as_integer();
    }

    return true;
  }

  bool Deserializer::serialize(const String &key, f32 &value) {
    if (*is_array_vec_.last()) {
      if ((*arrays_.last())->is_empty()) {
        return false;
      }

      if ((*arrays_.last())->pop()->as_floating()) {
        value = *(*arrays_.last())->pop()->as_floating();
        return true;
      }

      if ((*arrays_.last())->pop()->as_integer()) {
        value = *(*arrays_.last())->pop()->as_integer();
        return true;
      }
    } else {
      if (!(*objects_.last())->has(key)) {
        return false;
      }

      if ((*objects_.last())->get(key)->as_floating()) {
        value = *(*objects_.last())->get(key)->as_floating();
        return true;
      }

      if ((*objects_.last())->get(key)->as_integer()) {
        value = *(*objects_.last())->get(key)->as_integer();
        return true;
      }
    }

    return true;
  }

  bool Deserializer::serialize(const String &key, String &value) {
    if (*is_array_vec_.last()) {
      if ((*arrays_.last())->is_empty()) {
        return false;
      }

      value = *(*arrays_.last())->pop()->as_string();
    } else {
      if (!(*objects_.last())->has(key)) {
        return false;
      }

      value = *(*objects_.last())->get(key)->as_string();
    }

    return true;
  }

  bool Deserializer::serialize(const String &key, Vec2f &value) {
    begin_object(key);
    if (!serialize(String("x"), value.x)) {
      end_object();
      return false;
    }

    if (!serialize(String("y"), value.y)) {
      end_object();
      return false;
    }

    end_object();
    return true;
  }

  bool Deserializer::serialize(const String &key, Vec3f &value) {
    begin_object(key);
    if (!serialize(String("x"), value.x)) {
      end_object();
      return false;
    }

    if (!serialize(String("y"), value.y)) {
      end_object();
      return false;
    }

    if (!serialize(String("z"), value.z)) {
      end_object();
      return false;
    }

    end_object();
    return true;
  }

  bool Deserializer::serialize(const String &key, Vec4f &value) {
    begin_object(key);
    if (!serialize(String("x"), value.x)) {
      end_object();
      return false;
    }

    if (!serialize(String("y"), value.y)) {
      end_object();
      return false;
    }

    if (!serialize(String("z"), value.z)) {
      end_object();
      return false;
    }

    if (!serialize(String("w"), value.w)) {
      end_object();
      return false;
    }

    end_object();
    return true;
  }

  bool Deserializer::serialize(const String &key, Color3u8 &value) {
    begin_object(key);
    i32 r = 0, g = 0, b = 0;
    if (!serialize(String("r"), r)) {
      end_object();
      return false;
    }

    if (!serialize(String("g"), g)) {
      end_object();
      return false;
    }

    if (!serialize(String("b"), b)) {
      end_object();
      return false;
    }

    end_object();

    value = {u8(r), u8(g), u8(b)};
    return true;
  }

  bool Deserializer::serialize(const String &key, Color4u8 &value) {
    begin_object(key);
    i32 r = 0, g = 0, b = 0, a = 0;
    if (!serialize(String("r"), r)) {
      end_object();
      return false;
    }

    if (!serialize(String("g"), g)) {
      end_object();
      return false;
    }

    if (!serialize(String("b"), b)) {
      end_object();
      return false;
    }

    if (!serialize(String("a"), a)) {
      end_object();
      return false;
    }

    end_object();
    value = {u8(r), u8(g), u8(b), u8(a)};
    return true;
  }
} // namespace Flock::Serial::JSON
