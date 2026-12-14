#pragma once

#include "collect/hash_map.hpp"
#include "collect/string.hpp"
#include "collect/vec.hpp"
#include "common.hpp"

namespace Flock::JSON {
  enum class Type {
    Null,
    Integer,
    Floating,
    Boolean,
    String,
    Array,
    Object,
  };

  struct FLK_API Null {};

  class Value;

  using Array  = Vec<Value>;
  using Object = HashMap<String, Value>;

  class FLK_API Value {
    union {
      Null   null_ = {};
      i64    integer_;
      f64    floating_;
      bool   boolean_;
      String string_;
      Array  array_;
      Object object_;
    };

    Type type_ = Type::Null;

  public:
    static Value make_null();
    static Value make_int(i64 value = 0);
    static Value make_float(f64 value = 0.0);
    static Value make_bool(bool value = false);
    static Value make_string(const String &value = String(""));
    static Value make_array(const Array &value = {});
    static Value make_object(const Object &value = {});

    Value() = default;
    Value(const Value &other);
    Value &operator=(const Value &other);
    ~Value();

    Type type() const;
    bool is_null() const;

    const i64    *as_integer() const;
    const f64    *as_floating() const;
    const bool   *as_boolean() const;
    const String *as_string() const;
    const Array  *as_array() const;
    const Object *as_object() const;

    i64    *as_integer();
    f64    *as_floating();
    bool   *as_boolean();
    String *as_string();
    Array  *as_array();
    Object *as_object();
  };

  Maybe<Value> FLK_API parse(const String &json);
  String FLK_API       to_string(const Value &value);
} // namespace Flock::JSON
