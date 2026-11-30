#include "graphics/webgpu_renderer.hpp"

#include "collect/array.hpp"

namespace Flock::Graphics {
  static constexpr usize MAX_LIGHTS = 16;

  namespace {
    struct alignas(16) VSParams {
      Matrix4f model = Matrix4f::identity();
      Matrix4f view  = Matrix4f::identity();
      Matrix4f proj  = Matrix4f::identity();
    };

    struct alignas(16) FSParams {
      Vector4f color      = {1.0, 0.0, 1.0, 1.0};
      Vector3f camera_pos = {0.0, 0.0, 0.0};
      f32      _pad0      = 0.0f;
      Vector3f ambient    = {0.0, 0.0, 0.0};
      f32      roughness  = 0.0f;
      f32      metallic   = 0.0f;
    };

    struct alignas(16) Light {
      Vector3f color     = Vector3f::one();
      f32      _pad0     = 0.0f;
      Vector3f position  = Vector3f::zero();
      f32      intensity = 0.0f;
      f32      range     = 0.0f;
      f32      falloff   = 0.0f;
    };

    struct alignas(16) LightParams {
      Array<Light, MAX_LIGHTS> lights = {};
      u32                      count  = 0;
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
      .texture(2).sampler(3)
      .texture(4).sampler(5)
      .texture(6).sampler(7);

  const WebGPU::BindGroupLayout GROUP1 = WebGPU::BindGroupLayout{}
      .uniform(0, sizeof(LightParams));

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

  Maybe<WebGPURenderer> WebGPURenderer::make(const Window &window, RenderConfig config) {
    Maybe surface = WebGPU::Surface::make(
      window, {
        .width        = window.width(),
        .height       = window.height(),
        .present_mode = config.v_sync ? WebGPU::PresentMode::FIFO : WebGPU::PresentMode::Mailbox,
        .color_format = WebGPU::TextureFormat::RGBA8UNSrgb
      }
    );

    if (!surface) {
      surface = WebGPU::Surface::make(
        window, {
          .width        = window.width(),
          .height       = window.height(),
          .present_mode = config.v_sync ? WebGPU::PresentMode::FIFO : WebGPU::PresentMode::Mailbox,
          .color_format = WebGPU::TextureFormat::BGRA8UNSrgb
        }
      );
    }

    if (!surface) {
      LOG_ERR("Failed to create renderer: %s", "Surface creation failed");
      return {};
    }

    Maybe frame_alloc = BumpAllocator::make(FRAME_ALLOCATOR_SIZE);
    if (!frame_alloc) {
      LOG_ERR("Failed to create renderer: %s", "Frame allocator creation failed");
      return {};
    }

    WebGPURenderer renderer(frame_alloc.move(), surface.move(), config);
    renderer.aspect_ratio_ = f32(window.width()) / f32(window.height());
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

  bool WebGPURenderer::is_valid(RenderHandle<Image> handle) {
    return handle.id != INVALID_RENDERER_ID &&
           handle.id < textures_.len() &&
           handle.version == textures_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Sampler> handle) {
    return handle.id != INVALID_RENDERER_ID &&
           handle.id < samplers_.len() &&
           handle.version == samplers_[handle.id].version;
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

    if (!vertex) {
      LOG_ERR("Failed to upload mesh: %s", "Buffer creation failed");
      return {};
    }

    vertex->write(vertex_data.ptr(), vertex_data.size());

    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
    if (!mesh_free_list_.is_empty()) {
      id          = mesh_free_list_.pop().get();
      version     = meshes_[id].version;
      meshes_[id] = {
        .vertex  = vertex.move(),
        .version = version,
      };
    } else {
      id      = meshes_.len();
      version = 0;
      meshes_.push({
        .vertex  = vertex.move(),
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
      .bind_group1       = GROUP1,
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

  RenderHandle<Image> WebGPURenderer::upload(const Image &image) {
    Maybe tex = WebGPU::Texture::make({
      .width           = image.width,
      .height          = image.height,
      .mip_level_count = 1,
      .binding         = true,
      .copy_dst        = true,
    });

    if (!tex) {
      LOG_ERR("Failed to upload texture: %s", "Texture creation failed");
      return {};
    }

    WebGPU::TextureWriteConfig cfg{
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
        .version = version,
      };
    } else {
      id      = textures_.len();
      version = 0;
      textures_.push({
        .texture = tex.move(),
        .version = version,
      });
    }

    return {.id = id, .version = version};
  }

  RenderHandle<Sampler> WebGPURenderer::upload(const Sampler &sampler) {
    Maybe smpl = WebGPU::Sampler::make({
      .address_mode_u  = to_webgpu(sampler.wrap_mode),
      .address_mode_v  = to_webgpu(sampler.wrap_mode),
      .address_mode_w  = to_webgpu(sampler.wrap_mode),
      .mag_filter      = to_webgpu(sampler.mag_filter),
      .min_filter      = to_webgpu(sampler.min_filter),
      .mipmap_filter   = to_webgpu(sampler.mipmap_filter),
      .mip_level_count = 1,
    });

    if (!smpl) {
      LOG_ERR("Failed to upload sampler: %s", "Sampler creation failed");
      return {};
    }

    RendererID      id      = INVALID_RENDERER_ID;
    RendererVersion version = 0;
    if (!sampler_free_list_.is_empty()) {
      id            = sampler_free_list_.pop().get();
      version       = samplers_[id].version;
      samplers_[id] = {
        .sampler = smpl.move(),
        .version = version,
      };
    } else {
      id      = samplers_.len();
      version = 0;
      samplers_.push({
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

  void WebGPURenderer::unload(RenderHandle<Image> handle) {
    if (!is_valid(handle)) {
      return;
    }

    textures_[handle.id].version++;
    texture_free_list_.push(handle.id);
  }

  void WebGPURenderer::unload(RenderHandle<Sampler> handle) {
    if (!is_valid(handle)) {
      return;
    }

    samplers_[handle.id].version++;
    sampler_free_list_.push(handle.id);
  }

  void WebGPURenderer::resize_viewport(u16 width, u16 height) {
    surface_.configure({.width = width, .height = height});
    aspect_ratio_ = f32(width) / f32(height);
  }

  void WebGPURenderer::render(const SceneGraph &scene) {
    frame_allocator_.set_global();

    Maybe target = WebGPU::Texture::target(surface_);
    if (!target) {
      return;
    }

    Maybe render_view = WebGPU::RenderView::make(target.get(), {.multisample_count = config_.multisample_count});
    if (!render_view) {
      return;
    }

    render(render_view.get(), scene);

    frame_allocator_.reset();
    Allocator::pop_global();
    surface_.present();
  }

  void WebGPURenderer::render(WebGPU::RenderView &render_view, const SceneGraph &scene) {
    WebGPU::Texture default_tex = WebGPU::Texture::make({
      .width    = 1,
      .height   = 1,
      .binding  = true,
      .copy_dst = true,
    }).move();

    Color4u8 white = Color4u8::white();
    default_tex.write(&white, {.pixel_count = 1, .pixels_per_row = 1});
    WebGPU::Sampler default_smpl = WebGPU::Sampler::make({}).move();

    Color4u8           clear_color = scene.background_color;
    WebGPU::RenderPass pass        = WebGPU::RenderPass::begin(render_view, {.clear_color = clear_color}).move();

    WebGPU::Buffer    light_buf = make_light_buf(scene);
    WebGPU::BindGroup bind1     = WebGPU::BindGroup::begin(GROUP1).uniform(0, light_buf);
    pass.set_bind_group(1, bind1);

    Vec<WebGPU::Buffer> obj_buffers = {};
    for (auto obj: scene.opaque_objects) {
      draw(pass, obj_buffers, obj, scene);
    }

    pass.submit();
    obj_buffers.clear();
  }

  WebGPU::Buffer WebGPURenderer::make_vs_buf(const RenderObject &object, const SceneGraph &scene) const {
    VSParams vs_params{
      .model = object.transform,
      .view  = scene.camera.view_matrix(),
      .proj  = scene.camera.projection_matrix(aspect_ratio_),
    };

    WebGPU::Buffer vs_buf = WebGPU::Buffer::make({
      .size = sizeof(VSParams), .copy_dst = true, .uniform = true
    }).move();

    vs_buf.write(&vs_params, sizeof(vs_params));
    return vs_buf;
  }

  WebGPU::Buffer WebGPURenderer::make_fs_buf(const RenderObject &object, const SceneGraph &scene) const {
    FSParams fs_params{
      .color      = object.color.normalized(),
      .camera_pos = scene.camera.transform.position,
      .ambient    = scene.ambient_light.color.normalized() * scene.ambient_light.intensity,
      .roughness  = object.roughness,
      .metallic   = object.metallic,
    };

    WebGPU::Buffer fs_buf = WebGPU::Buffer::make({
      .size = sizeof(FSParams), .copy_dst = true, .uniform = true
    }).move();

    fs_buf.write(&fs_params, sizeof(fs_params));
    return fs_buf;
  }

  WebGPU::Buffer WebGPURenderer::make_light_buf(const SceneGraph &scene) const {
    auto lights = Vec<Light>(scene.point_lights.len() + scene.direct_lights.len());
    for (auto [position, color, intensity, range, falloff]: scene.point_lights) {
      lights.push({
        .color     = color.normalized(),
        .position  = position,
        .intensity = intensity,
        .range     = range,
        .falloff   = falloff,
      });
    }

    for (const auto &[position, direction, color, intensity, range]: scene.direct_lights) {
      lights.push({
        .color     = color.normalized(),
        .position  = -direction.normalized(),
        .intensity = intensity,
        .range     = range,
        .falloff   = 0.0f,
      });
    }

    LightParams light_params = {};
    for (usize i = 0; i < light_params.lights.len() && i < lights.len(); i++) {
      // TODO: sort based on distance to camera
      light_params.lights[i].color     = lights[i].color.normalized();
      light_params.lights[i].position  = lights[i].position;
      light_params.lights[i].range     = lights[i].range;
      light_params.lights[i].falloff   = lights[i].falloff;
      light_params.lights[i].intensity = lights[i].intensity;
      light_params.count               = i + 1;
    }

    WebGPU::Buffer light_buf = WebGPU::Buffer::make({
      .size = sizeof(LightParams), .copy_dst = true, .uniform = true
    }).move();

    light_buf.write(&light_params, sizeof(light_params));
    return light_buf;
  }

  void WebGPURenderer::draw(
    WebGPU::RenderPass & pass,
    Vec<WebGPU::Buffer> &buf_vec,
    const RenderObject & object,
    const SceneGraph &   scene
  ) {
    static WebGPU::Texture default_tex = WebGPU::Texture::make({
      .width    = 1,
      .height   = 1,
      .binding  = true,
      .copy_dst = true,
    }).move();

    static WebGPU::Sampler default_smpl = WebGPU::Sampler::make({}).move();

    Color4u8 white = Color4u8::white();
    default_tex.write(&white, {.pixel_count = 1, .pixels_per_row = 1});

    if (!is_valid(object.shader) || !is_valid(object.mesh)) {
      return;
    }

    WebGPU::RenderPipeline &pipeline       = shaders_[object.shader.id].pipeline;
    WebGPU::Buffer &        vertex         = meshes_[object.mesh.id].vertex;
    WebGPU::Texture *       color_tex      = nullptr;
    WebGPU::Sampler *       color_smpl     = nullptr;
    WebGPU::Texture *       roughness_tex  = nullptr;
    WebGPU::Sampler *       roughness_smpl = nullptr;
    WebGPU::Texture *       metallic_tex   = nullptr;
    WebGPU::Sampler *       metallic_smpl  = nullptr;

    if (is_valid(object.color_texture) && is_valid(object.color_sampler)) {
      color_tex  = &textures_[object.color_texture.id].texture;
      color_smpl = &samplers_[object.color_sampler.id].sampler;
    } else {
      color_tex  = &default_tex;
      color_smpl = &default_smpl;
    }

    if (is_valid(object.roughness_texture) && is_valid(object.roughness_sampler)) {
      roughness_tex  = &textures_[object.roughness_texture.id].texture;
      roughness_smpl = &samplers_[object.roughness_sampler.id].sampler;
    } else {
      roughness_tex  = &default_tex;
      roughness_smpl = &default_smpl;
    }

    if (is_valid(object.metallic_texture) && is_valid(object.metallic_sampler)) {
      metallic_tex  = &textures_[object.metallic_texture.id].texture;
      metallic_smpl = &samplers_[object.metallic_sampler.id].sampler;
    } else {
      metallic_tex  = &default_tex;
      metallic_smpl = &default_smpl;
    }

    WebGPU::Buffer vs_buf = make_vs_buf(object, scene);
    WebGPU::Buffer fs_buf = make_fs_buf(object, scene);

    WebGPU::BindGroup bind0 = WebGPU::BindGroup::begin(GROUP0);
    bind0.uniform(0, vs_buf)
        .uniform(1, fs_buf)
        .texture(2, *color_tex).sampler(3, *color_smpl)
        .texture(4, *roughness_tex).sampler(5, *roughness_smpl)
        .texture(6, *metallic_tex).sampler(7, *metallic_smpl);

    pass.set_pipeline(pipeline)
        .set_vertex_buffer(0, vertex)
        .set_bind_group(0, bind0)
        .draw(vertex.size() / VERTEX_LAYOUT.stride());

    buf_vec.push(std::move(vs_buf));
    buf_vec.push(std::move(fs_buf));
  }

  WebGPU::Texture WebGPURenderer::bake_shadow_maps(const SceneGraph &scene) {
    UNIMPLEMENTED();
  }

  WebGPU::Texture WebGPURenderer::bake_shadow_map(const DirectLight &light, const SceneGraph &scene) {
    WebGPU::Texture texture = WebGPU::Texture::make(
      {
        .width    = 2048,
        .height   = 2048,
        .format   = WebGPU::TextureFormat::Depth32F,
        .binding  = true,
        .copy_dst = true,
        .render   = true,
      }
    ).move();

    WebGPU::RenderView view = WebGPU::RenderView::make(
      texture, {
        .depth_format      = WebGPU::TextureFormat::Depth32F,
        .multisample_count = 1,
      }
    ).move();

    Transform transform{};
    transform.position = light.position;

    SceneGraph shadow_scene{
      .opaque_objects = scene.opaque_objects,
      .camera         = {.transform = transform, .projection = Projection::Orthographic}
    };

    render(view, shadow_scene);
    return texture;
  }
}
