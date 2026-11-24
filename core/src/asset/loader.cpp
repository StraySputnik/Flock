#include "asset/loader.hpp"

#define TOBJ_ENABLE_MMAP
#define TOBJ_ENABLE_MULTITHREADING
#define TOBJ_ENABLE_SIMD
#include <stbi.h>
#include <tiny_obj_c.h>

#include "file_system/directory.hpp"
#include "file_system/file.hpp"
#include "json/json.hpp"
#include "serial/json/json_serial.hpp"

namespace Flock::Asset {
  Maybe<Loader> Loader::create(const char *asset_directory) {
    return create(Filepath::from_c_str(asset_directory));
  }

  Maybe<Loader> Loader::create(const Filepath &asset_directory) {
    if (!FileSystem::Directory::exists(asset_directory)) {
      LOG_INF("Directory %s does not exist, creating directory", asset_directory.to_string().c_str());
      if (!FileSystem::Directory::create(asset_directory)) {
        LOG_ERR("Failed to create asset directory %s", asset_directory.to_string().c_str());
        return {};
      }
    }

    Loader loader     = {};
    loader.asset_dir_ = asset_directory;
    auto files        = FileSystem::Directory::list_files(asset_directory, true).get();
    for (auto &filepath: files) {
      if (filepath.extension() == "png") {
        auto path = filepath.relative_to(asset_directory).get();
        loader.load<Image>(path);
      }

      if (filepath.extension() == "obj") {
        auto path = filepath.relative_to(asset_directory).get();
        loader.load<Mesh>(path);
      }

      if (filepath.extension() == "wgsl") {
        auto path = filepath.relative_to(asset_directory).get();
        loader.load<Shader>(path);
      }

      if (filepath.extension() == "mat") {
        auto path = filepath.relative_to(asset_directory).get();
        loader.load<Material>(path);
      }
    }

    return loader;
  }

  Loader::Loader(Loader &&other) noexcept {
    assets_           = std::move(other.assets_);
    asset_allocators_ = std::move(other.asset_allocators_);
    asset_dir_        = std::move(other.asset_dir_);
  }

  Loader &Loader::operator=(Loader &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    assets_           = std::move(other.assets_);
    asset_allocators_ = std::move(other.asset_allocators_);
    asset_dir_        = std::move(other.asset_dir_);

    return *this;
  }

  Loader::~Loader() {
    release();
  }

  void Loader::release() {
    for (const auto &[id, asset]: assets_) {
      if (asset.type == AssetType::Image) {
        unload<Image>({.id = id});
      } else if (asset.type == AssetType::Mesh) {
        unload<Mesh>({.id = id});
      } else if (asset.type == AssetType::Shader) {
        unload<Shader>({.id = id});
      } else if (asset.type == AssetType::Material) {
        unload<Material>({.id = id});
      } else {
        ASSERT(false, "Unknown asset type");
      }
    }

    assets_.release();
    asset_allocators_.release();
    asset_dir_ = {};
  }

  Maybe<Mesh> Loader::load_mesh_impl(const Filepath &asset_path) {
    if (asset_path.extension() != "obj") {
      return {};
    }

    tobj_scene_f           scene;
    const tobj_load_config cfg  = tobj_default_config(); // triangulate = true
    tobj_diag              diag = {
      .on_message = nullptr,
      .user_data  = nullptr,
      .warn       = nullptr,
      .warn_len   = 0,
      .err        = nullptr,
      .err_len    = 0,
    };

    String path_string = asset_path.to_string();
    path_string.push('\0');

    Maybe<File> file = File::open(asset_path, FileMode::ReadOnly);
    if (!file) {
      LOG_ERR("Failed to load mesh %s: Failed to open file", asset_path.to_string().c_str());
      return {};
    }

    usize size = file->size();
    auto  ptr  = static_cast<byte *>(alloc(nullptr, size));
    file->read_exact(ptr, size, 0);
    if (tobj_load_obj_from_memory_f(&scene, ptr, size, &cfg, &diag) != TOBJ_OK) {
      if (diag.err) {
        LOG_ERR("Failed to load mesh %s: %s", asset_path.to_string().c_str(), diag.err);
      }

      return {};
    }

    Mesh result{};

    const tobj_mesh_f *mesh = &scene.shapes[0].mesh;
    for (size_t i = 0; i < mesh->num_indices; i++) {
      const auto [vertex_index, normal_index, tex_coord_index] = mesh->indices[i];

      const f32 x  = scene.attrib.vertices.ptr[3 * vertex_index + 0];
      const f32 y  = scene.attrib.vertices.ptr[3 * vertex_index + 1];
      const f32 z  = -scene.attrib.vertices.ptr[3 * vertex_index + 2]; // OBJ is right-handed
      const f32 nx = scene.attrib.normals.ptr[3 * normal_index + 0];
      const f32 ny = scene.attrib.normals.ptr[3 * normal_index + 1];
      const f32 nz = scene.attrib.normals.ptr[3 * normal_index + 2];

      f32 u = 0.0f, v = 0.0f;
      if (scene.attrib.texcoords.ptr) {
        u = scene.attrib.texcoords.ptr[2 * tex_coord_index + 0];
        v = scene.attrib.texcoords.ptr[2 * tex_coord_index + 1];
      }

      result.vertices.push(Vector3f::xyz(x, y, z));
      result.normals.push(Vector3f::xyz(nx, ny, nz));
      result.tex_coords.push(Vector2f::xy(u, v));
      result.indices.push(i);
    }

    tobj_scene_free_f(&scene);
    tobj_diag_free(&diag, nullptr);
    Flock::release(nullptr, ptr, size);

    LOG_INF("Loaded mesh %s", asset_path.to_string().c_str());

    return result;
  }

  Maybe<Image> Loader::load_image_impl(const Filepath &asset_path) {
    using FileSystem::File;
    Maybe<File> file = File::open(asset_path, FileMode::ReadOnly);
    if (!file) {
      return {};
    }

    const usize size = file->size();
    void *      ptr  = alloc(nullptr, size);
    if (!ptr) {
      LOG_ERR("Failed to load image %s: Failed to allocate memory", asset_path.to_string().c_str());
      return {};
    }

    file->read_exact(ptr, size, 0);

    constexpr i32 N = 4;

    i32   x, y, channels;
    byte *data = stbi_load_from_memory(static_cast<const stbi_uc *>(ptr), i32(size), &x, &y, &channels, N);
    if (!data) {
      return {};
    }

    Image result;
    result.width  = x;
    result.height = y;
    result.pixels.reserve(x * y);
    for (usize j = 0; j < static_cast<usize>(y); j++) {
      for (usize i = 0; i < static_cast<usize>(x); i++) {
        Color4u8 color{};
        color.r = data[(j * x + i) * N + 0];
        color.g = data[(j * x + i) * N + 1];
        color.b = data[(j * x + i) * N + 2];
        color.a = data[(j * x + i) * N + 3];

        result.pixels.push(color);
      }
    }

    stbi_image_free(data);
    Flock::release(nullptr, ptr, size);

    LOG_INF("Loaded image %s", asset_path.to_string().c_str());
    return result;
  }

  Maybe<Shader> Loader::load_shader_impl(const Filepath &asset_path) {
    using FileSystem::File;
    Maybe<File> file = File::open(asset_path, FileMode::ReadOnly);
    if (!file) {
      return {};
    }

    Maybe<String> string = file->to_string();
    if (!string) {
      LOG_ERR("Failed to load shader %s: Failed to allocate memory", asset_path.to_string().c_str());
      return {};
    }

    LOG_INF("Loaded shader %s", asset_path.to_string().c_str());
    return Shader{.source = *string};
  }

  Maybe<Material> Loader::load_material_impl(const Filepath &asset_path) {
    using FileSystem::File;
    Maybe<File> file = File::open(asset_path, FileMode::ReadOnly);
    if (!file) {
      return {};
    }

    Maybe<String> maybe = file->to_string();
    if (!maybe) {
      LOG_ERR("Failed to load material %s: Failed to allocate memory", asset_path.to_string().c_str());
      return {};
    }

    const String             string = maybe.move();
    const Maybe<JSON::Value> value  = JSON::parse(string);
    if (!value || value->type() != JSON::Type::Object) {
      LOG_ERR("Failed to load material %s: Failed to parse material data", asset_path.to_string().c_str());
      return {};
    }

    JSON::Object obj = *value->as_object();

    Material                   result{};
    Serial::JSON::Deserializer deserializer = Serial::JSON::Deserializer::create(obj);

    String shader_path = "";
    if (!deserializer.serialize("shader", shader_path)) {
      LOG_ERR("Failed to load material %s: failed to deserialize 'shader'", asset_path.to_string().c_str());
      return {};
    }

    result.shader = get<Shader>(shader_path.c_str());

    if (!deserializer.serialize("color", result.color)) {
      LOG_ERR("Failed to load material %s: failed to deserialize 'color'", asset_path.to_string().c_str());
      return {};
    }

    if (!deserializer.serialize("roughness", result.roughness)) {
      LOG_ERR("Failed to load material %s: failed to deserialize 'roughness'", asset_path.to_string().c_str());
      return {};
    }

    if (!deserializer.serialize("metallic", result.metallic)) {
      LOG_ERR("Failed to load material %s: failed to deserialize 'metallic'", asset_path.to_string().c_str());
      return {};
    }

    LOG_INF("Loaded material %s", asset_path.to_string().c_str());
    return result;
  }
}
