#include "collect/string.hpp"

#include <cstring>

namespace Flock {
  bool is_lowercase(char ch) {
    return ch >= 'a' && ch <= 'z';
  }

  bool is_uppercase(char ch) {
    return ch >= 'A' && ch <= 'Z';
  }

  bool is_whitespace(char ch) {
    return ch == ' ' || ch == '\t' || ch == '\v' || ch == '\r' || ch == '\n';
  }

  bool is_alpha(char ch) {
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
  }

  bool is_numeric(char ch) {
    return ch >= '0' && ch <= '9';
  }

  bool is_hex_numeric(char ch) {
    return is_numeric(ch) || (to_lowercase(ch) >= 'a' && to_lowercase(ch) <= 'f');
  }

  bool is_alphanum(char ch) {
    return is_alpha(ch) || is_numeric(ch);
  }

  char to_lowercase(const char ch) {
    if (is_uppercase(ch)) {
      return static_cast<char>(static_cast<i32>(ch) + 'a' - 'A');
    }

    return ch;
  }

  char to_uppercase(const char ch) {
    if (is_lowercase(ch)) {
      return static_cast<char>(static_cast<i32>(ch) + 'A' - 'a');
    }

    return ch;
  }

  StringSlice::StringSlice(const char *ptr, const usize len) {
    ptr_ = ptr;
    len_ = len;
  }

  StringSlice::StringSlice(const char *c_str) {
    ptr_ = c_str;
    len_ = strlen(c_str);
  }

  usize StringSlice::len() const {
    return len_;
  }

  bool StringSlice::is_empty() const {
    return len_ == 0;
  }

  bool StringSlice::starts_with(const StringSlice &str) const {
    if (str.len() > len_) {
      return false;
    }

    if (str.len() == len_) {
      return *this == str;
    }

    for (usize i = 0; i < str.len(); i++) {
      if (ptr_[i] != str[i]) {
        return false;
      }
    }

    return true;
  }

  bool StringSlice::starts_with(const char *c_str) const {
    return starts_with(StringSlice(c_str));
  }

  bool StringSlice::ends_with(const StringSlice &str) const {
    if (str.len() > len_) {
      return false;
    }

    if (str.len() == len_) {
      return *this == str;
    }

    for (usize i = len_ - str.len(); i < len_; i++) {
      if (ptr_[i] != str[i - (len_ - str.len())]) {
        return false;
      }
    }

    return true;
  }

  bool StringSlice::ends_with(const char *c_str) const {
    return ends_with(StringSlice(c_str));
  }

  const char *StringSlice::get(const usize idx) const {
    if (idx >= len_) {
      return nullptr;
    }

    return ptr_ + idx;
  }

  const char &StringSlice::operator[](const usize idx) const {
    ASSERT(idx < len_, "Out of bounds access");
    return ptr_[idx];
  }

  const char *StringSlice::first() const {
    return get(0);
  }

  const char *StringSlice::last() const {
    return get(len_ - 1);
  }

  String StringSlice::to_string() const {
    auto str = String(len_);
    for (const auto c: *this) {
      str.push(c);
    }

    return str;
  }

  bool StringSlice::operator==(const char *other) const {
    const usize len = strlen(other);
    if (len_ != len) {
      return false;
    }

    for (usize i = 0; i < len_; i++) {
      if (ptr_[i] != other[i]) {
        return false;
      }
    }

    return true;
  }

  bool StringSlice::operator!=(const char *other) const {
    return !(*this == other);
  }

  bool StringSlice::operator==(const StringSlice &other) const {
    if (len_ != other.len_) {
      return false;
    }

    for (usize i = 0; i < len_; i++) {
      if (ptr_[i] != other[i]) {
        return false;
      }
    }

    return true;
  }

  bool StringSlice::operator!=(const StringSlice &other) const {
    return !(*this == other);
  }

  const char *StringSlice::begin() const {
    return ptr_;
  }

  const char *StringSlice::end() const {
    return ptr_ + len_;
  }

  Vec<StringSlice> StringSlice::split(char delim) const {
    return split_by([&](char c) { return c == delim; });
  }

  Vec<StringSlice> StringSlice::split_by_whitespace() const {
    return split_by(is_whitespace);
  }

  Maybe<bool> StringSlice::to_bool() const {
    if (*this == "true") {
      return true;
    }
    if (*this == "false") {
      return false;
    }

    return {};
  }

  Maybe<i32> StringSlice::to_i32() const {
    Maybe out = to_i64();
    if (out) {
      return static_cast<i32>(out.get());
    }

    return {};
  }

  Maybe<f32> StringSlice::to_f32() const {
    Maybe out = to_f64();
    if (out) {
      return static_cast<f32>(out.get());
    }

    return {};
  }

  Maybe<i64> StringSlice::to_i64() const {
    auto parse_digit = [](char c, i32 base) -> Maybe<u8> {
      if (base <= 10 && is_numeric(c)) {
        return c - '0';
      }

      if (base == 16) {
        if (is_numeric(c)) {
          return c = '0';
        }

        if (to_lowercase(c) >= 'a' && to_lowercase(c) <= 'f') {
          return to_lowercase(c) - 'a' + 10;
        }
      }

      return {};
    };

    i32  base = 10;
    bool neg  = false;
    i32  i    = 0;

    if (len_ > i + 1) {
      if (ptr_[i] == '-') {
        neg = true;
        i++;
      } else if (ptr_[i] == '+') {
        neg = false;
        i++;
      }
    }

    if (len_ > i + 2) {
      if (ptr_[i] == '0' && ptr_[i + 1] == 'b') {
        base = 2;
        i    += 2;
      }
      if (ptr_[i] == '0' && ptr_[i + 1] == 'o') {
        base = 8;
        i    += 2;
      }
      if (ptr_[i] == '0' && ptr_[i + 1] == 'x') {
        base = 16;
        i    += 2;
      }
    }

    i64 num = 0;
    for (; i < len_; i++) {
      Maybe n = parse_digit(ptr_[i], base);
      if (!n) {
        return {};
      }

      num *= base;
      num += *n;
    }

    return neg ? -num : num;
  }

  Maybe<f64> StringSlice::to_f64() const {
    auto parse_digit = [](char c) -> Maybe<u8> {
      if (is_numeric(c)) {
        return c - '0';
      }

      return {};
    };

    f64   num           = 0;
    bool  decimal       = false;
    bool  neg           = false;
    bool  has_exp       = false;
    i64   exp           = 0;
    usize decimal_count = 1;

    for (usize i = 0; i < len_; i++) {
      if (ptr_[i] == '.') {
        decimal = true;
        continue;
      }

      if (to_lowercase(ptr_[i]) == 'e') {
        has_exp = true;
        StringSlice s(ptr_ + i + 1, len_ - i - 1);
        Maybe n = s.to_i64();
        if (!n) {
          return {};
        }

        exp = n.get();
        break;
      }

      if (ptr_[i] == '-' && i == 0) {
        neg = true;
        continue;
      }

      if (ptr_[i] == '+' && i == 0) {
        neg = false;
        continue;
      }

      Maybe maybe = parse_digit(ptr_[i]);
      if (!maybe) {
        return {};
      }

      f64 n = f64(*maybe);

      if (decimal) {
        usize j = decimal_count;
        while (j) {
          n *= 0.1;
          j--;
        }

        decimal_count++;
      } else {
        num *= 10.0;
      }

      num += n;
    }

    if (neg) {
      num = -num;
    }

    if (has_exp) {
      while (exp > 0) {
        num *= 10.0;
        exp--;
      }

      while (exp < 0) {
        num *= 0.1;
        exp++;
      }
    }

    return num;
  }

  String::String() {
    chars_ = Vec<char>(1);
    chars_.push('\0');
  }

  String::String(const usize capacity) {
    chars_ = Vec<char>(capacity + 1);
    chars_.push('\0');
  }

  String::String(const char *c_str) {
    const usize len = strlen(c_str);
    chars_          = Vec<char>(len + 1);
    for (usize i = 0; i < len; i++) {
      chars_.push(c_str[i]);
    }

    chars_.push('\0');
  }

  void String::release() {
    chars_.release();
  }

  void String::reserve(const usize capacity) {
    return chars_.reserve(capacity);
  }

  void String::reserve_exact(const usize capacity) {
    return chars_.reserve_exact(capacity);
  }

  void String::shrink_to(const usize min_capacity) {
    return chars_.shrink_to(min_capacity + 1);
  }

  void String::shrink_to_fit() {
    return chars_.shrink_to_fit();
  }

  usize String::len() const {
    if (chars_.len() == 0) {
      return 0;
    }

    return chars_.len() - 1;
  }

  usize String::size() const {
    if (chars_.size() == 0) {
      return 0;
    }

    return chars_.size() - 1;
  }

  usize String::capacity() const {
    if (chars_.capacity() == 0) {
      return 0;
    }

    return chars_.capacity() - 1;
  }

  Allocator *String::allocator() const {
    return chars_.allocator();
  }

  bool String::is_empty() const {
    return len() == 0;
  }

  char *String::ptr() {
    return chars_.ptr();
  }

  const char *String::ptr() const {
    return chars_.ptr();
  }

  const char *String::c_str() const {
    return chars_.ptr();
  }

  bool String::starts_with(const StringSlice &str) const {
    return as_slice().starts_with(str);
  }

  bool String::starts_with(const char *c_str) const {
    return as_slice().starts_with(c_str);
  }

  bool String::ends_with(const StringSlice &str) const {
    return as_slice().ends_with(str);
  }

  bool String::ends_with(const char *c_str) const {
    return as_slice().ends_with(c_str);
  }

  char *String::get(const usize idx) {
    ASSERT(idx < len(), "Out of bounds access");
    return chars_.get(idx);
  }

  char &String::operator[](const usize idx) {
    ASSERT(idx < len(), "Out of bounds access");
    return chars_[idx];
  }

  char *String::first() {
    return is_empty() ? nullptr : chars_.first();
  }

  char *String::last() {
    return is_empty() ? nullptr : chars_.get(len() - 1);
  }

  const char *String::get(const usize idx) const {
    ASSERT(idx < len(), "Out of bounds access");
    return chars_.get(idx);
  }

  const char &String::operator[](const usize idx) const {
    ASSERT(idx < len(), "Out of bounds access");
    return chars_[idx];
  }

  const char *String::first() const {
    return is_empty() ? nullptr : chars_.first();
  }

  const char *String::last() const {
    return is_empty() ? nullptr : chars_.get(len() - 1);
  }

  bool String::contains(const char ch) const {\
    for (usize i = 0; i < len(); i++) {
      if (chars_[i] == ch) {
        return true;
      }
    }
    return false;
  }

  void String::push(const char element) {
    if (chars_.is_empty()) {
      chars_.push('\0');
    }

    chars_[chars_.len() - 1] = element;
    chars_.push('\0');
  }

  void String::push_str(const StringSlice str) {
    chars_.reserve(str.len());
    for (usize i = 0; i < str.len(); i++) {
      push(str[i]);
    }
  }

  void String::push_str(const char *c_str) {
    return push_str(StringSlice(c_str, strlen(c_str)));
  }

  void String::insert(const usize idx, const char ch) {
    ASSERT(idx <= len(), "Out of bounds access");
    chars_.insert(idx, ch);
  }

  void String::insert_str(const usize idx, const StringSlice str) {
    ASSERT(idx <= len(), "Out of bounds access");

    const usize n       = str.len();
    const usize old_len = len();

    chars_.reserve(n);
    chars_.resize(chars_.len() + n, '\0');
    for (usize i = old_len + 1; i > idx; i--) {
      chars_[i - 1 + n] = chars_[i - 1];
    }

    for (usize i = 0; i < n; i++) {
      chars_[idx + i] = str[i];
    }
  }

  void String::insert_str(const usize idx, const char *c_str) {
    return insert_str(idx, StringSlice(c_str, strlen(c_str)));
  }

  Maybe<char> String::pop() {
    chars_.pop();
    const Maybe<char> result = chars_.pop();
    chars_.push('\0');
    return result;
  }

  char String::remove(const usize idx) {
    ASSERT(idx < len(), "Out of bounds access");
    return chars_.remove(idx);
  }

  char String::swap_remove(const usize idx) {
    ASSERT(idx < len(), "Out of bounds access");
    chars_.swap(idx, len() - 1);
    return chars_.remove(len() - 1);
  }

  void String::grow(const usize new_len, const char value) {
    if (new_len > len()) {
      resize(new_len, value);
    }
  }

  void String::truncate(const usize new_len) {
    if (new_len >= len()) {
      return;
    }

    chars_.truncate(new_len + 1);
    chars_[new_len] = '\0';
  }

  void String::clear() {
    truncate(0);
  }

  void String::resize(const usize new_len, const char value) {
    chars_.pop();
    chars_.resize(new_len, value);
    chars_.push('\0');
  }

  void String::swap(const usize a, const usize b) {
    ASSERT(a < len() && b < len(), "Out of bounds access");
    return chars_.swap(a, b);
  }

  void String::reverse() {
    chars_.pop();
    chars_.reverse();
    chars_.push('\0');
  }

  void String::sort() {
    chars_.pop();
    chars_.sort();
    chars_.push('\0');
  }

  void String::fill(const char value) {
    chars_.pop();
    chars_.fill(value);
    chars_.push('\0');
  }

  String String::to_lowercase() const {
    String str = *this;
    return str.make_lowercase();
  }

  String String::to_uppercase() const {
    String str = *this;
    return str.make_uppercase();
  }

  String &String::make_lowercase() {
    for (usize i = 0; i < len(); i++) {
      char &ch = *get(i);
      ch       = Flock::to_lowercase(ch);
    }

    return *this;
  }

  String &String::make_uppercase() {
    for (usize i = 0; i < len(); i++) {
      char &ch = *get(i);
      ch       = Flock::to_uppercase(ch);
    }

    return *this;
  }

  String String::split_off(const usize at) {
    ASSERT(at <= len(), "Out of bounds access");
    String str{};
    str.chars_ = chars_.split_off(at);
    chars_.push('\0');
    return str;
  }

  Pair<StringSlice, StringSlice> String::split_at(const usize at) const {
    ASSERT(at <= len(), "Out of bounds access");
    const auto first  = StringSlice(chars_.ptr(), at);
    const auto second = StringSlice(chars_.ptr() + at, len() - at);
    return {.first = first, .second = second};
  }

  Maybe<StringSlice> String::line(usize n) const {
    usize begin = INVALID;
    usize len   = 0;
    for (usize i = 0; i < chars_.len(); i++) {
      const char c = chars_[i];

      if (begin == INVALID && n == 0) {
        begin = i;
      }

      if (c == '\n' || c == '\0') {
        if (n == 0) {
          len = i - begin;
          break;
        }

        n--;
      }
    }

    if (len == 0) {
      return {};
    }

    return StringSlice(chars_.ptr() + begin, len);
  }

  Maybe<usize> String::findn(const char c, usize n) const {
    for (usize i = 0; i < len(); i++) {
      if (chars_[i] == c) {
        if (n == 0) {
          return i;
        }
        n--;
      }
    }
    return {};
  }

  Maybe<usize> String::rfindn(const char c, usize n) const {
    for (usize i = len(); i > 0; i--) {
      if (chars_[i - 1] == c) {
        if (n == 0) {
          return i - 1;
        }
        n--;
      }
    }
    return {};
  }

  Maybe<usize> String::find(const char c) const {
    return findn(c, 0);
  }

  Maybe<usize> String::rfind(const char c) const {
    return rfindn(c, 0);
  }

  Maybe<usize> String::rfindn(const StringSlice string, usize n) const {
    if (string.len() > len()) {
      return {};
    }

    for (usize i = len() - string.len() + 1; i > 0; i--) {
      if (get(i - 1, string.len()) == string) {
        if (n == 0) {
          return i - 1;
        }
        n--;
      }
    }

    return {};
  }

  Maybe<usize> String::findn(const StringSlice string, usize n) const {
    if (string.len() > len()) {
      return {};
    }

    for (usize i = 0; i + string.len() <= len(); i++) {
      if (get(i, string.len()) == string) {
        if (n == 0) {
          return i;
        }
        n--;
      }
    }

    return {};
  }

  Maybe<usize> String::find(const StringSlice string) const {
    return findn(string, 0);
  }

  Maybe<usize> String::rfind(const StringSlice string) const {
    return rfindn(string, 0);
  }

  Maybe<usize> String::rfindn(const char *c_str, usize n) const {
    return rfindn(StringSlice(c_str), n);
  }

  Maybe<usize> String::findn(const char *c_str, usize n) const {
    return findn(StringSlice(c_str), n);
  }

  Maybe<usize> String::find(const char *c_str) const {
    return find(StringSlice(c_str));
  }

  Maybe<usize> String::rfind(const char *c_str) const {
    return rfind(StringSlice(c_str));
  }

  void String::replacen(const char c, const char replace, const usize n) {
    chars_.pop();
    chars_.replacen(c, replace, n);
    chars_.push('\0');
  }

  void String::rreplacen(const char c, const char replace, const usize n) {
    chars_.pop();
    chars_.rreplacen(c, replace, n);
    chars_.push('\0');
  }

  void String::replace(const char c, const char replace) {
    chars_.pop();
    chars_.replace(c, replace);
    chars_.push('\0');
  }

  void String::rreplace(const char c, const char replace) {
    chars_.pop();
    chars_.rreplace(c, replace);
    chars_.push('\0');
  }

  void String::replace_all(const char c, const char replace) {
    chars_.pop();
    chars_.replace_all(c, replace);
    chars_.push('\0');
  }

  StringSlice String::as_slice() const {
    return StringSlice(chars_.ptr(), len());
  }

  StringSlice String::get(const usize first, const usize length) const {
    ASSERT(first + length <= len(), "Out of bounds access");
    return StringSlice(chars_.ptr() + first, length);
  }

  bool String::operator==(const String &other) const {
    return chars_ == other.chars_;
  }

  bool String::operator!=(const String &other) const {
    return !(*this == other);
  }

  bool String::operator==(const char *other) const {
    const usize other_len = strlen(other);
    if (other_len != len()) {
      return false;
    }

    for (usize i = 0; i < other_len; i++) {
      if (chars_[i] != other[i]) {
        return false;
      }
    }

    return true;
  }

  bool String::operator!=(const char *other) const {
    return !(*this == other);
  }

  String String::operator+(const StringSlice &other) const {
    String string(len() + other.len());
    string.push_str(*this);
    string.push_str(other);
    return string;
  }

  String String::operator+(const char *other) const {
    return *this + StringSlice(other);
  }

  String::operator StringSlice() const {
    return as_slice();
  }

  char *String::begin() {
    return chars_.begin();
  }

  char *String::end() {
    return chars_.begin() + len();
  }

  const char *String::begin() const {
    return chars_.begin();
  }

  const char *String::end() const {
    return chars_.begin() + len();
  }

  Vec<StringSlice> String::split(char delim) const {
    return as_slice().split(delim);
  }

  Vec<StringSlice> String::split_by_whitespace() const {
    return as_slice().split_by_whitespace();
  }

  Maybe<bool> String::to_bool() const {
    return as_slice().to_bool();
  }

  Maybe<i32> String::to_i32() const {
    return as_slice().to_i32();
  }

  Maybe<f32> String::to_f32() const {
    return as_slice().to_f32();
  }

  Maybe<i64> String::to_i64() const {
    return as_slice().to_i64();
  }

  Maybe<f64> String::to_f64() const {
    return as_slice().to_f64();
  }

  Hash hash(const String &string) {
    return hash(string.first(), string.len());
  }

  static void ensure_decimal(char *buf, size_t cap) {
    for (const char *p = buf; *p; ++p) {
      if (*p == '.' || *p == 'e' || *p == 'E' || *p == 'n' || *p == 'N' || *p == 'i' || *p == 'I') {
        return;
      }
    }

    const usize len = strlen(buf);
    if (len + 2 < cap) {
      buf[len]     = '.';
      buf[len + 1] = '0';
      buf[len + 2] = '\0';
    }
  }

  String to_string(i32 value) {
    char buf[12] = {};
    snprintf(buf, 12, "%i", int(value));
    return String(buf);
  }

  String to_string(f32 value) {
    char buf[17] = {};
    snprintf(buf, 17, "%.9g", value);
    ensure_decimal(buf, sizeof(buf));
    return String(buf);
  }

  String to_string(i64 value) {
    char buf[21] = {};
    snprintf(buf, 21, "%lli", (long long) (value));
    return String(buf);
  }

  String to_string(f64 value) {
    char buf[26] = {};
    snprintf(buf, 26, "%.17g", value);
    ensure_decimal(buf, sizeof(buf));
    return String(buf);
  }
}
