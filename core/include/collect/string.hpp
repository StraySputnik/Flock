#pragma once

#include "common.hpp"
#include "hash.hpp"
#include "pair.hpp"
#include "vec.hpp"

namespace Flock {
  class String;

  bool is_lowercase(char ch);
  bool is_uppercase(char ch);
  bool is_whitespace(char ch);
  bool is_alpha(char ch);
  bool is_numeric(char ch);
  bool is_alphanum(char ch);
  char to_lowercase(char ch);
  char to_uppercase(char ch);

  class FLK_API StringSlice {
    const char *ptr_ = nullptr;
    usize       len_ = 0;

  public:
    static StringSlice create(const char *ptr, usize len);
    static StringSlice from_c_str(const char *c_str);

    usize len() const;
    bool  is_empty() const;

    bool starts_with(const StringSlice &str) const;
    bool starts_with(const char *c_str) const;
    bool ends_with(const StringSlice &str) const;
    bool ends_with(const char *c_str) const;

    const char *get(usize idx) const;
    const char &operator[](usize idx) const;
    const char *first() const;
    const char *last() const;

    String to_string() const;

    bool operator==(const char *other) const;
    bool operator!=(const char *other) const;
    bool operator==(const StringSlice &other) const;
    bool operator!=(const StringSlice &other) const;

    const char *begin() const;
    const char *end() const;

    Vec<StringSlice> split(char delim) const;
    Vec<StringSlice> split_by_whitespace() const;

    template<typename Pred>
    Vec<StringSlice> split_by(Pred &&pred) const {
      Vec<StringSlice> parts = {};
      const char *     ptr   = ptr_;
      usize            len   = 0;

      for (usize i = 0; i < len_; i++) {
        len++;
        if (!pred(ptr_[i])) {
          continue;
        }

        if (len > 1) {
          parts.push(create(ptr, len - 1));
        }

        ptr += len;
        len = 0;
      }

      parts.push(create(ptr, len));
      return parts;
    }

    Maybe<bool> to_bool() const;
    Maybe<i32>  to_i32() const;
    Maybe<f32>  to_f32() const;
    Maybe<i64>  to_i64() const;
    Maybe<f64>  to_f64() const;
  };

  class FLK_API String {
    Vec<char> chars_ = {};

  public:
    static String empty();
    static String with_capacity(usize capacity);
    static String from_c_str(const char *c_str);

    String() = default;
    String(const char *c_str);

    void release();

    void reserve(usize capacity);
    void reserve_exact(usize capacity);
    void shrink_to(usize min_capacity);
    void shrink_to_fit();

    usize       len() const;
    usize       size() const;
    usize       capacity() const;
    Allocator * allocator() const;
    bool        is_empty() const;
    char *      ptr();
    const char *ptr() const;
    const char *c_str() const;

    bool starts_with(const StringSlice &str) const;
    bool starts_with(const char *c_str) const;
    bool ends_with(const StringSlice &str) const;
    bool ends_with(const char *c_str) const;

    char *get(usize idx);
    char &operator[](usize idx);
    char *first();
    char *last();

    const char *get(usize idx) const;
    const char &operator[](usize idx) const;
    const char *first() const;
    const char *last() const;
    bool        contains(char ch) const;

    void        push(char element);
    void        push_str(StringSlice str);
    void        push_str(const char *c_str);
    void        insert(usize idx, char ch);
    void        insert_str(usize idx, StringSlice str);
    void        insert_str(usize idx, const char *c_str);
    Maybe<char> pop();
    char        remove(usize idx);
    char        swap_remove(usize idx);
    void        grow(usize new_len, char value);
    void        truncate(usize new_len);
    void        clear();
    void        resize(usize len, char value);
    void        swap(usize a, usize b);
    void        reverse();
    void        sort();
    void        fill(char value);

    String to_lowercase() const;
    String to_uppercase() const;

    String &make_lowercase();
    String &make_uppercase();

    String split_off(usize at);

    Pair<StringSlice, StringSlice> split_at(usize at) const;
    Maybe<StringSlice>             line(usize n) const;
    StringSlice                    as_slice() const;
    StringSlice                    get(usize first, usize len) const;

    Maybe<usize> rfindn(char c, usize n) const;
    Maybe<usize> findn(char c, usize n) const;
    Maybe<usize> find(char c) const;
    Maybe<usize> rfind(char c) const;

    Maybe<usize> rfindn(StringSlice string, usize n) const;
    Maybe<usize> findn(StringSlice string, usize n) const;
    Maybe<usize> find(StringSlice string) const;
    Maybe<usize> rfind(StringSlice string) const;

    Maybe<usize> rfindn(const char *c_str, usize n) const;
    Maybe<usize> findn(const char *c_str, usize n) const;
    Maybe<usize> find(const char *c_str) const;
    Maybe<usize> rfind(const char *c_str) const;

    void replacen(char c, char replace, usize n);
    void rreplacen(char c, char replace, usize n);
    void replace(char c, char replace);
    void rreplace(char c, char replace);
    void replace_all(char c, char replace);

    bool operator==(const String &other) const;
    bool operator!=(const String &other) const;

    bool operator==(const char *other) const;
    bool operator!=(const char *other) const;

    String operator+(const StringSlice &other) const;
    String operator+(const char *other) const;

    operator StringSlice() const;

    char *                    begin();
    char *                    end();
    const char *begin() const;
    const char *end() const;

    Vec<StringSlice> split(char delim) const;
    Vec<StringSlice> split_by_whitespace() const;

    template<typename Pred>
    Vec<StringSlice> split_by(Pred &&pred) const {
      return as_slice().split_by(std::forward<Pred>(pred));
    }

    Maybe<bool> to_bool() const;
    Maybe<i32>  to_i32() const;
    Maybe<f32>  to_f32() const;
    Maybe<i64>  to_i64() const;
    Maybe<f64>  to_f64() const;
  };

  FLK_API Hash hash(const String &string);

  FLK_API String to_string(i32 value);
  FLK_API String to_string(f32 value);
  FLK_API String to_string(i64 value);
  FLK_API String to_string(f64 value);
}
