#pragma once

#include "asset.hpp"
#include "common.hpp"
#include "debug/log.hpp"
#include "file_system/path.hpp"
#include "graphics/graphics.hpp"
#include "math/vector.hpp"

namespace Flock::Asset {
  class FLK_API Loader {
    enum class AssetType : u8 {
      Mesh,
      Image,
      Shader,
      Material,
    };

    struct Asset {
      AssetType type = AssetType::Mesh;
      void *    data = nullptr;
    };

    Filepath                        asset_dir_        = {};
    HashMap<u64, Asset>             assets_           = {};
    HashMap<AssetType, Allocator *> asset_allocators_ = {};

  public:
    static Maybe<Loader> make(const char *asset_directory);
    static Maybe<Loader> make(const Filepath &asset_directory);

    Loader(const Loader &) = delete;
    Loader(Loader &&other) noexcept;
    Loader &operator=(const Loader &) = delete;
    Loader &operator=(Loader &&other) noexcept;
    ~Loader();

    void clear();

    template<typename T>
    Maybe<Handle<T>> load(const Filepath &asset_path) {
      Maybe<T> data = {};

      Filepath path = asset_dir_;
      path.join(asset_path);
      if constexpr (std::is_same_v<T, Mesh>) {
        data = std::move(load_mesh_impl(path));
      } else if constexpr (std::is_same_v<T, Image>) {
        data = std::move(load_image_impl(path));
      } else if constexpr (std::is_same_v<T, Shader>) {
        data = std::move(load_shader_impl(path));
      } else if constexpr (std::is_same_v<T, Material>) {
        data = std::move(load_material_impl(path));
      }

      if (!data) {
        return {};
      }

      void *data_ptr = alloc(asset_allocators_[asset_type_of<T>()], sizeof(T), alignof(T));
      ASSERT(data_ptr, "Allocation failed");
      new(data_ptr) T(data.move());

      const Asset asset{
        .type = asset_type_of<T>(),
        .data = data_ptr,
      };

      Handle<T> handle(asset_path.to_string().c_str());
      assets_[handle.id] = asset;
      return handle;
    }

    template<typename T>
    void unload(Handle<T> asset) {
      if (!asset.is_valid()) {
        return;
      }

      const AssetID id = asset.id;
      if (!assets_.get(id) || assets_.get(id)->type != asset_type_of<T>()) {
        return;
      }

      T *ptr = static_cast<T *>(assets_.get(id)->data);
      ptr->~T();
      Flock::release(asset_allocators_[asset_type_of<T>()], ptr, sizeof(T));
      assets_.remove(id);

      LOG_INF("Unloaded asset with ID %llu", id);
    }

    template<typename T>
    bool is_loaded(Handle<T> handle) {
      return resolve(handle) != nullptr;
    }

    template<typename T>
    T *resolve(Handle<T> handle) {
      if (!handle.is_valid()) {
        return nullptr;
      }

      Asset *asset = assets_.get(handle.id);
      if (!asset) {
        // TODO: Search for asset in asset directory and load it
        return nullptr;
      }

      void *data = asset->data;
      if (asset->type != asset_type_of<T>()) {
        return nullptr;
      }

      return static_cast<T *>(data);
    }

    template<typename T>
    void set_allocator(Allocator *allocator) {
      for (auto &[asset_id, asset]: assets_) {
        if (asset.type != asset_type_of<T>()) {
          continue;
        }

        asset.data = realloc_to(
          asset_allocators_[asset.type],
          allocator, asset.data,
          sizeof(T),
          sizeof(T),
          alignof(T)
        );

        ASSERT(asset.data, "Allocation failed");
      }

      asset_allocators_[asset_type_of<T>()] = allocator;
    }

  private:
    static Maybe<Mesh>     load_mesh_impl(const Filepath &asset_path);
    static Maybe<Image>    load_image_impl(const Filepath &asset_path);
    static Maybe<Shader>   load_shader_impl(const Filepath &asset_path);
    static Maybe<Material> load_material_impl(const Filepath &asset_path);

    template<typename T>
    static AssetType asset_type_of() {
      if constexpr (std::is_same_v<T, Mesh>) {
        return AssetType::Mesh;
      } else if constexpr (std::is_same_v<T, Image>) {
        return AssetType::Image;
      } else if constexpr (std::is_same_v<T, Shader>) {
        return AssetType::Shader;
      } else if constexpr (std::is_same_v<T, Material>) {
        return AssetType::Material;
      } else {
        static_assert(false);
      }

      UNREACHABLE();
    }

    Loader() = default;
  };
}

namespace Flock {
  using AssetLoader = Asset::Loader;
}
