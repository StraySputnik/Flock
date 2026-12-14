#pragma once

#include "collect/string.hpp"
#include "common.hpp"

namespace Flock::FileSystem {
  class FLK_API Path {
    String      root_  = {};
    Vec<String> parts_ = {};

  public:
#ifdef PLATFORM_WINDOWS
    static constexpr char NATIVE_SEP = '\\';
#else
    static constexpr char NATIVE_SEP = '/';
#endif

    Path() = default;
    explicit Path(const String &path);
    explicit Path(const char *path);

    bool               is_empty() const;
    bool               has_root() const;
    bool               is_absolute() const;
    bool               is_relative() const;
    const String      &root() const;
    const Vec<String> &components() const;

    String filename() const;
    String extension() const;
    String stem() const;

    Path        parent() const;
    Path        with_filename(StringSlice name) const;
    Path        with_extension(StringSlice extension) const;
    Path        normalized() const;
    Maybe<Path> relative_to(const Path &path) const;

    Path &normalize();
    Path &join(const Path &path);

    String to_string() const;
    String to_native_string() const;

    bool operator==(const Path &other) const;
    bool operator!=(const Path &other) const;

  private:
    static bool same_root(const String &a, const String &b);
    void        parse(StringSlice slice);
  };
} // namespace Flock::FileSystem

namespace Flock {
  using Filepath = FileSystem::Path;
}
