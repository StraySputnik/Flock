#include "graphics/webgpu_renderer.hpp"

namespace Flock::Graphics {
  namespace {
    struct VSParams {
      Matrix4f model = Matrix4f::identity();
      Matrix4f view  = Matrix4f::identity();
      Matrix4f proj  = Matrix4f::identity();
    };

    struct FSParams {
      Vector4f color     = {1.0, 0.0, 1.0, 1.0};
      f32      roughness = 0.0f;
      f32      metallic  = 0.0f;
      f32      _pad[2];
    };

    struct LightParams {
      Light lights[16] = {};
    };
  }

  static constexpr usize FRAME_ALLOCATOR_SIZE = 1024 * 1024;

  const WebGPU::VertexLayout VERTEX_LAYOUT = WebGPU::VertexLayout{}
      .push(0, WebGPU::VertexFormat::Float32x3)
      .push(1, WebGPU::VertexFormat::Float32x3)
      .push(2, WebGPU::VertexFormat::Float32x2);

  const WebGPU::BindGroupLayout GROUP0 = WebGPU::BindGroupLayout{}
      .vs_uniform(0, sizeof(VSParams))
      .fs_uniform(1, sizeof(FSParams))
      .texture_2d(2)
      .sampler(3);

  static WebGPU::AddressMode to_webgpu(WrapMode wrap_mode) {
    switch (wrap_mode) {
      case WrapMode::Clamp: return WebGPU::AddressMode::ClampToEdge;
      case WrapMode::Mirror: return WebGPU::AddressMode::MirrorRepeat;
      case WrapMode::Repeat: return WebGPU::AddressMode::Repeat;
      default: PANIC();
    }
  }

  static WebGPU::FilterMode to_webgpu(FilterMode filter_mode) {
    switch (filter_mode) {
      case FilterMode::Linear: return WebGPU::FilterMode::Linear;
      case FilterMode::Nearest: return WebGPU::FilterMode::Nearest;
      default: PANIC();
    }
  }

  Maybe<WebGPURenderer> WebGPURenderer::make(const Window &window, RendererConfig config) {
    Maybe surface = WebGPU::Surface::make(
      window, {
        .width        = window.width(),
        .height       = window.height(),
        .present_mode = config.v_sync ? WebGPU::PresentMode::FIFO : WebGPU::PresentMode::Mailbox,
      }
    );

    if (!surface) {
      LOG_ERR("Failed to create renderer: %s", "Surface creation failed");
      return {};
    }

    Maybe frame_alloc = BumpAllocator::make(FRAME_ALLOCATOR_SIZE);
    if (!frame_alloc) {
      LOG_ERR("Failed to create renderer: %s", "Frame allocator creation failed");
      return {};
    }

    Maybe vs = WebGPU::Buffer::make({
      .size     = sizeof(VSParams),
      .copy_dst = true,
      .uniform  = true,
    });

    Maybe fs = WebGPU::Buffer::make({
      .size     = sizeof(FSParams),
      .copy_dst = true,
      .uniform  = true,
    });

    if (!vs || !fs) {
      LOG_ERR("Failed to create renderer: %s", "Uniform buffer creation failed");
      return {};
    }

    WebGPURenderer renderer(frame_alloc.move(), surface.move(), vs.move(), fs.move(), config);
    return renderer;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Mesh> handle) {
    return handle.id != INVALID_RENDERER_ID &&
           handle.id < meshes_.len() &&
           handle.version == meshes_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Shader> handle) {
    return handle.id != INVALID_RENDERER_ID &&
           handle.id < shaders_.len() &&
           handle.version == shaders_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Texture> handle) {
    return handle.id != INVALID_RENDERER_ID &&
           handle.id < textures_.len() &&
           handle.version == textures_[handle.id].version;
  }

  RenderHandle<Mesh> WebGPURenderer::upload(const Mesh &mesh) {
    Vec<f32> vertex_data = {};
    for (usize i = 0; i < mesh.indices.len(); i++) {
      usize idx = mesh.indices[i];
      vertex_data.push(mesh.vertices[idx].x);
      vertex_data.push(mesh.vertices[idx].y);
      vertex_data.push(mesh.vertices[idx].z);
      vertex_data.push(mesh.normals[idx].x);
      vertex_data.push(mesh.normals[idx].y);
      vertex_data.push(mesh.normals[idx].z);
      vertex_data.push(mesh.tex_coords[idx].x);
      vertex_data.push(mesh.tex_coords[idx].y);
    }

    Maybe vertex = WebGPU::Buffer::make({
      .size     = vertex_data.size(),
      .copy_dst = true,
      .vertex   = true,
    });

    Maybe index = WebGPU::Buffer::make({
      .size     = mesh.indices.size(),
      .copy_dst = true,
      .index    = true,
    });

    if (!vertex || !index) {
      LOG_ERR("Failed to upload mesh: %s", "Buffer creation failed");
      return {};
    }

    vertex->write(vertex_data.ptr(), vertex_data.size());
    index->write(mesh.indices.ptr(), mesh.indices.size());

    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
    if (!mesh_free_list_.is_empty()) {
      id          = mesh_free_list_.pop().get();
      version     = meshes_[id].version;
      meshes_[id] = {
        .vertex  = vertex.move(),
        .index   = index.move(),
        .version = version,
      };
    } else {
      id      = meshes_.len();
      version = 0;
      meshes_.push({
        .vertex  = vertex.move(),
        .index   = index.move(),
        .version = version,
      });
    }

    return {.id = id, .version = version};
  }

  RenderHandle<Shader> WebGPURenderer::upload(const String &source) {
    Maybe pipeline = WebGPU::RenderPipeline::compile({
      .wgsl_source       = source,
      .vertex_layout     = VERTEX_LAYOUT,
      .bind_group0       = GROUP0,
      .multisample_count = config_.multisample_count,
    });

    if (!pipeline.has_value()) {
      LOG_ERR("Failed to upload shader: %s", "Render pipeline creation failed");
      return {};
    }

    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
    if (!shader_free_list_.is_empty()) {
      id           = shader_free_list_.pop().get();
      version      = shaders_[id].version;
      shaders_[id] = {
        .pipeline = pipeline.move(),
        .version  = version,
      };
    } else {
      id      = shaders_.len();
      version = 0;
      shaders_.push({
        .pipeline = pipeline.move(),
        .version  = version,
      });
    }

    return {.id = id, .version = version};
  }

  RenderHandle<Texture> WebGPURenderer::upload(const Image &image, Sampler sampler) {
    Maybe tex = WebGPU::Texture2D::make({
      .width           = image.width,
      .height          = image.height,
      .mip_level_count = 1,
      .binding         = true,
      .copy_dst        = true,
    });

    Maybe smpl = WebGPU::Sampler::make({
      .address_mode_u  = to_webgpu(sampler.wrap_mode),
      .address_mode_v  = to_webgpu(sampler.wrap_mode),
      .address_mode_w  = to_webgpu(sampler.wrap_mode),
      .mag_filter      = to_webgpu(sampler.mag_filter),
      .min_filter      = to_webgpu(sampler.min_filter),
      .mipmap_filter   = to_webgpu(sampler.mipmap_filter),
      .mip_level_count = 1,
    });

    if (!tex || !smpl) {
      LOG_ERR("Failed to upload texture: %s", "Texture creation failed");
      return {};
    }

    WebGPU::Texture2DWriteConfig cfg{
      .pixel_count    = image.width * image.height,
      .pixels_per_row = image.width,
      .mip_level      = 0
    };

    tex->write(image.pixels.ptr(), cfg);

    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
    if (!texture_free_list_.is_empty()) {
      id            = texture_free_list_.pop().get();
      version       = textures_[id].version;
      textures_[id] = {
        .texture = tex.move(),
        .sampler = smpl.move(),
        .version = version,
      };
    } else {
      id      = textures_.len();
      version = 0;
      textures_.push({
        .texture = tex.move(),
        .sampler = smpl.move(),
        .version = version,
      });
    }

    return {.id = id, .version = version};
  }

  void WebGPURenderer::unload(RenderHandle<Mesh> handle) {
    if (!is_valid(handle)) {
      return;
    }

    meshes_[handle.id].version++;
    mesh_free_list_.push(handle.id);
  }

  void WebGPURenderer::unload(RenderHandle<Shader> handle) {
    if (!is_valid(handle)) {
      return;
    }

    shaders_[handle.id].version++;
    shader_free_list_.push(handle.id);
  }

  void WebGPURenderer::unload(RenderHandle<Texture> handle) {
    if (!is_valid(handle)) {
      return;
    }

    textures_[handle.id].version++;
    texture_free_list_.push(handle.id);
  }

  void WebGPURenderer::resize_viewport(u16 width, u16 height) {
    surface_.configure({.width = width, .height = height});
  }

  void WebGPURenderer::render(const RenderScene &scene) {
    frame_allocator_.set_global();

    WebGPU::Texture2D default_tex = WebGPU::Texture2D::make({
      .width    = 1,
      .height   = 1,
      .binding  = true,
      .copy_dst = true,
    }).move();
    Color4u8 white = Color4u8::white();
    default_tex.write(&white, {.pixel_count = 1, .pixels_per_row = 1});
    WebGPU::Sampler default_smpl = WebGPU::Sampler::make({}).move();

    WebGPU::RenderView render_view = WebGPU::RenderView::from_surface(
      surface_, {
        .multisample_count = config_.multisample_count
      }
    ).move();

    WebGPU::RenderPass pass = WebGPU::RenderPass::begin(render_view, {.clear_color = scene.bg_color}).move();
    for (auto cmd: scene.opaque_queue) {
      if (!is_valid(cmd.shader) || !is_valid(cmd.mesh)) {
        continue;
      }

      WebGPU::RenderPipeline &pipeline   = shaders_[cmd.shader.id].pipeline;
      WebGPU::Buffer &        vertex     = meshes_[cmd.mesh.id].vertex;
      WebGPU::Buffer &        index      = meshes_[cmd.mesh.id].index;
      WebGPU::Texture2D *     color_tex  = nullptr;
      WebGPU::Sampler *       color_smpl = nullptr;

      if (is_valid(cmd.color_texture)) {
        color_tex  = &textures_[cmd.color_texture.id].texture;
        color_smpl = &textures_[cmd.color_texture.id].sampler;
      } else {
        color_tex  = &default_tex;
        color_smpl = &default_smpl;
      }

      VSParams vs_params{
        .model = cmd.transform,
        .view  = scene.view,
        .proj  = scene.projection,
      };

      FSParams fs_params{
        .color     = cmd.color.normalized(),
        .roughness = cmd.roughness,
        .metallic  = cmd.metallic,
      };

      vs_uniform_buf_.write(&vs_params, sizeof(vs_params));
      fs_uniform_buf_.write(&fs_params, sizeof(fs_params));

      WebGPU::BindGroup bind = WebGPU::BindGroup::begin(GROUP0);
      bind.uniform(0, vs_uniform_buf_)
          .uniform(1, fs_uniform_buf_)
          .texture_2d(2, *color_tex)
          .sampler(3, *color_smpl);

      pass.set_pipeline(pipeline)
          .set_vertex_buffer(0, vertex)
          .set_index_buffer(index, WebGPU::IndexFormat::Uint32)
          .set_bind_group(0, bind)
          .draw_indexed(index.size() / sizeof(u32));
    }

    pass.submit();
    frame_allocator_.reset();
    Allocator::pop_global();
    surface_.present();
  }
}
