#pragma once

#include "common.hpp"
#include "path.hpp"

namespace Flock::FileSystem {
  struct FLK_API DirectoryEntry {
    Filepath path         = {};
    bool     is_directory = false;
  };

  class FLK_API Directory {
  public:
    static bool                       exists(const Filepath &filepath);
    static bool                       make(const Filepath &filepath);
    static Maybe<Vec<DirectoryEntry>> list(const Filepath &filepath, bool recursive = false);
    static Maybe<Vec<Filepath>>       list_files(const Filepath &filepath, bool recursive = false);
  };
} // namespace Flock::FileSystem
