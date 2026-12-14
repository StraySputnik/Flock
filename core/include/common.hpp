#pragma once

#include <algorithm>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace Flock {
#ifdef _WIN32
  static constexpr bool WINDOWS = true;
#define PLATFORM_WINDOWS 1
#else
  static constexpr bool WINDOWS = false;
#endif

#ifdef __linux__
  static constexpr bool LINUX = true;
#define PLATFORM_LINUX 1
#define PLATFORM_UNIX 1
#else
  static constexpr bool LINUX = false;
#endif

#ifdef __APPLE__
  static constexpr bool MAC_OS = true;
#define PLATFORM_MAC_OS 1
#define PLATFORM_UNIX 1
#else
  static constexpr bool MAC_OS = false;
#endif

  static constexpr bool UNIX = LINUX || MAC_OS;

#ifdef PLATFORM_WINDOWS
#include <BaseTsd.h>
  using isize = SSIZE_T;
#elif defined(PLATFORM_UNIX)
  using isize = ssize_t;
#endif

#ifdef __clang__
#define PLATFORM_CLANG 1
  static constexpr bool CLANG = true;
#else
  static constexpr bool CLANG = false;
#endif

#if defined(__GNUC__) && !defined(__clang__)
#define PLATFORM_GCC 1
  static constexpr bool GCC = true;
#else
  static constexpr bool GCC = false;
#endif

#ifdef _MSC_VER
#define PLATFORM_MSVC 1
  static constexpr bool MSVC = true;
#else
  static constexpr bool MSVC = false;
#endif

#ifdef NDEBUG
  static constexpr bool DEBUG = false;
#else
#define PLATFORM_DEBUG 1
  static constexpr bool DEBUG = true;
#endif

#ifdef PLATFORM_WINDOWS
#if FLK_SHARED_BUILD
#define FLK_API __declspec(dllexport)
#else
#define FLK_API __declspec(dllimport)
#endif
#else
#if FLK_SHARED_BUILD
#define FLK_API __attribute__((visibility("default")))
#else
#define FLK_API
#endif
#endif

#define PANIC() abort()

#if defined(PLATFORM_GCC) || defined(PLATFORM_CLANG)
#define UNREACHABLE() __builtin_unreachable()
#elif defined(PLATFORM_MSVC)
#define UNREACHABLE() __assume(0)
#else
#define UNREACHABLE()
#endif

#ifdef PLATFORM_DEBUG
#define ASSERT(c, msg)                                                                                                 \
  do {                                                                                                                 \
    if (!(c)) {                                                                                                        \
      fprintf(stderr, "Assertion Failed: (%s), Message: \"%s\" at %s:%i\n", #c, msg, __FILE__, __LINE__);              \
      PANIC();                                                                                                         \
    }                                                                                                                  \
  } while (0)
#else
#define ASSERT(c, msg)
#endif

#define UNIMPLEMENTED()                                                                                                \
  ASSERT(false, "Unimplemented");                                                                                      \
  UNREACHABLE()

#define LOG_INF(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_inf(fmt, __VA_ARGS__)
#define LOG_WRN(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_wrn(fmt, __VA_ARGS__)
#define LOG_ERR(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_err(fmt, __VA_ARGS__)
#define LOG_FTL(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_ftl(fmt, __VA_ARGS__)

#ifdef PLATFORM_DEBUG
#define LOG_TRC(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_trc(fmt, __VA_ARGS__)
#define LOG_DBG(fmt, ...) Flock::Debug::Logger::get_or_make("Flock").log_dbg(fmt, __VA_ARGS__)
#else
#define LOG_TRC(fmt, ...)
#define LOG_DBG(fmt, ...)
#endif

  using u8  = uint8_t;
  using u16 = uint16_t;
  using u32 = uint32_t;
  using u64 = uint64_t;

  using i8  = int8_t;
  using i16 = int16_t;
  using i32 = int32_t;
  using i64 = int64_t;

  using usize = size_t;

  using f32 = float;
  using f64 = double;

  using byte = unsigned char;

  static constexpr u8  MAX_U8  = 255u;
  static constexpr u16 MAX_U16 = 65535u;
  static constexpr u32 MAX_U24 = 16777215u;
  static constexpr u32 MAX_U32 = 4294967295u;
  static constexpr u64 MAX_U64 = 18446744073709551615u;
  static constexpr i8  MAX_I8  = 127;
  static constexpr i16 MAX_I16 = 32767;
  static constexpr i32 MAX_I24 = 8388607;
  static constexpr i32 MAX_I32 = 2147483647;
  static constexpr i64 MAX_I64 = 9223372036854775807;

  static constexpr u64   INVALID_64 = MAX_U64;
  static constexpr u32   INVALID_32 = MAX_U32;
  static constexpr usize INVALID    = static_cast<i32>(sizeof(void *)) == 8 ? INVALID_64 : INVALID_32;

  using TypeID = u64;

  static constexpr TypeID INVALID_TYPE_ID = INVALID_64;

  TypeID FLK_API get_next_type_id();

  template<typename T>
  TypeID get_type_id() {
    static TypeID id = get_next_type_id();
    return id;
  }
} // namespace Flock
