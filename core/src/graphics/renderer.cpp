#include "graphics/renderer.hpp"

namespace Flock::Graphics {
  void ResourceCache::set_loader(AssetLoader &loader) {
    loader_ = &loader;
  }

  void ResourceCache::set_renderer(Renderer &renderer) {
    renderer_ = &renderer;
  }

  RenderHandle<Mesh> ResourceCache::resolve(AssetHandle<Mesh> handle) {
    if (!renderer_ || !loader_) {
      return {};
    }

    if (meshes_.has(handle)) {
      return meshes_[handle];
    }

    Mesh *mesh = loader_->resolve(handle);
    if (!mesh) {
      return {};
    }

    RenderHandle<Mesh> render_handle = renderer_->upload(*mesh);
    if (render_handle.id != INVALID_RENDERER_ID) {
      meshes_[handle] = render_handle;
    }

    return render_handle;
  }

  RenderHandle<Shader> ResourceCache::resolve(AssetHandle<Shader> handle) {
    if (!renderer_ || !loader_) {
      return {};
    }

    if (shaders_.has(handle)) {
      return shaders_[handle];
    }

    Shader *shader = loader_->resolve(handle);
    if (!shader) {
      return {};
    }

    RenderHandle<Shader> render_handle = renderer_->upload(shader->source);
    if (render_handle.id != INVALID_RENDERER_ID) {
      shaders_[handle] = render_handle;
    }

    return render_handle;
  }

  RenderHandle<Texture> ResourceCache::resolve(AssetHandle<Image> handle) {
    if (!renderer_ || !loader_) {
      return {};
    }

    if (textures_.has(handle)) {
      return textures_[handle];
    }

    Image *image = loader_->resolve(handle);
    if (!image) {
      return {};
    }

    RenderHandle<Texture> render_handle = renderer_->upload(*image, {});
    if (render_handle.id != INVALID_RENDERER_ID) {
      textures_[handle] = render_handle;
    }

    return render_handle;
  }

  void ResourceCache::collect() {
    if (!renderer_ || !loader_) {
      return;
    }

    Vec<AssetHandle<Mesh>>   stale_meshes   = {};
    Vec<AssetHandle<Shader>> stale_shaders  = {};
    Vec<AssetHandle<Image>>  stale_textures = {};

    for (auto &[cpu, gpu]: meshes_) {
      if (!loader_->is_loaded(cpu)) {
        renderer_->unload(gpu);
        stale_meshes.push(cpu);
      }
    }

    for (auto &[cpu, gpu]: shaders_) {
      if (!loader_->is_loaded(cpu)) {
        renderer_->unload(gpu);
        stale_shaders.push(cpu);
      }
    }

    for (auto &[cpu, gpu]: textures_) {
      if (!loader_->is_loaded(cpu)) {
        renderer_->unload(gpu);
        stale_textures.push(cpu);
      }
    }

    for (auto h: stale_meshes) {
      meshes_.remove(h);
    }

    for (auto h: stale_shaders) {
      shaders_.remove(h);
    }

    for (auto h: stale_textures) {
      textures_.remove(h);
    }
  }
}
