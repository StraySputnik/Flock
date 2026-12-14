#include "graphics/webgpu_renderer.hpp"

#include "collect/array.hpp"

namespace Flock::Graphics {
  static constexpr usize MAX_LIGHTS = 16;

  namespace {
    struct alignas(16) WGSLCamera {
      Mat4x4f view_proj = Mat4x4f::identity();
      Vec3f   position  = {};
    };

    struct alignas(16) WGSLLight {
      Vec3f position  = {};
      f32   range     = 0.0f;
      Vec3f direction = {};
      u32   kind      = 0;
      Vec3f color     = {};
      f32   intensity = 0.0f;
    };

    struct alignas(16) LightParams {
      Vec3f                        ambient_color = {};
      u32                          light_count   = 0;
      Array<WGSLLight, MAX_LIGHTS> lights        = {};
    };

    struct alignas(16) WGSLMaterial {
      Vec4f base_color_factor = {};
      f32   metallic_factor   = 0.0f;
      f32   roughness_factor  = 0.0f;
      f32   normal_scale      = 0.0f;
    };

    struct alignas(16) WGSLObject {
      Mat4x4f model = Mat4x4f::identity();
    };
  } // namespace

  static constexpr usize FRAME_ALLOCATOR_SIZE = 1024 * 1024;
  static constexpr u32   LIGHT_KIND_DIRECT    = 0;
  static constexpr u32   LIGHT_KIND_POINT     = 1;

  const WebGPU::VertexLayout VERTEX_LAYOUT = WebGPU::VertexLayout{}
                                                 .push(0, WebGPU::VertexFormat::Float32x3)
                                                 .push(1, WebGPU::VertexFormat::Float32x3)
                                                 .push(2, WebGPU::VertexFormat::Float32x2);

  const WebGPU::BindGroupLayout GROUP0 =
      WebGPU::BindGroupLayout{}
          .uniform({.binding = 0, .size = sizeof(WGSLCamera), .vertex = true, .fragment = true})
          .uniform({.binding = 1, .size = sizeof(LightParams), .fragment = true});

  const WebGPU::BindGroupLayout SHADOW_GROUP0 =
      WebGPU::BindGroupLayout{}.uniform({.binding = 0, .size = sizeof(WGSLCamera), .vertex = true, .fragment = true});

  const WebGPU::BindGroupLayout GROUP1 = WebGPU::BindGroupLayout{}
                                             .uniform({.binding = 0, .size = sizeof(WGSLMaterial), .fragment = true})
                                             .sampler({.binding = 1, .fragment = true})
                                             .texture({.binding = 2, .fragment = true})
                                             .texture({.binding = 3, .fragment = true})
                                             .texture({.binding = 4, .fragment = true});

  const WebGPU::BindGroupLayout GROUP2 =
      WebGPU::BindGroupLayout{}.uniform({.binding = 0, .size = sizeof(WGSLObject), .vertex = true});

  static WebGPU::AddressMode to_webgpu(WrapMode wrap_mode) {
    switch (wrap_mode) {
      case WrapMode::Clamp:
        return WebGPU::AddressMode::ClampToEdge;
      case WrapMode::Mirror:
        return WebGPU::AddressMode::MirrorRepeat;
      case WrapMode::Repeat:
        return WebGPU::AddressMode::Repeat;
      default:
        PANIC();
    }
  }

  static WebGPU::FilterMode to_webgpu(FilterMode filter_mode) {
    switch (filter_mode) {
      case FilterMode::Linear:
        return WebGPU::FilterMode::Linear;
      case FilterMode::Nearest:
        return WebGPU::FilterMode::Nearest;
      default:
        PANIC();
    }
  }

  Maybe<WebGPURenderer> WebGPURenderer::make(const Window &window, RenderConfig config) {
    WebGPU::TextureFormat format  = WebGPU::TextureFormat::None;
    auto                  formats = WebGPU::Surface::supported_color_formats(window);
    if (formats.is_empty()) {
      LOG_ERR("Failed to create renderer: %s", "No supported color formats for surface");
      return {};
    }

    for (auto fmt: formats) {
      if (fmt == WebGPU::TextureFormat::RGBA8UNSrgb || fmt == WebGPU::TextureFormat::BGRA8UNSrgb) {
        format = fmt;
        break;
      }
    }

    if (format == WebGPU::TextureFormat::None) {
      format = formats[0];
    }

    Maybe surface = WebGPU::Surface::make(
        window, {
                    .width        = window.width(),
                    .height       = window.height(),
                    .present_mode = config.v_sync ? WebGPU::PresentMode::FIFO : WebGPU::PresentMode::Mailbox,
                    .color_format = format,
                });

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
    return handle.id != INVALID_RENDERER_ID && handle.id < meshes_.len() &&
           handle.version == meshes_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Shader> handle) {
    return handle.id != INVALID_RENDERER_ID && handle.id < shaders_.len() &&
           handle.version == shaders_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Image> handle) {
    return handle.id != INVALID_RENDERER_ID && handle.id < textures_.len() &&
           handle.version == textures_[handle.id].version;
  }

  bool WebGPURenderer::is_valid(RenderHandle<Sampler> handle) {
    return handle.id != INVALID_RENDERER_ID && handle.id < samplers_.len() &&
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
        .bind_group2       = GROUP2,
        .color_format      = surface_.color_format(),
        .depth_format      = WebGPU::TextureFormat::Depth32F,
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
        .pixel_count = image.width * image.height, .pixels_per_row = image.width, .mip_level = 0};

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
    surface_.configure({.width = width, .height = height, .color_format = surface_.color_format()});
    aspect_ratio_ = f32(width) / f32(height);
  }

  void WebGPURenderer::render(const SceneGraph &scene) {
    frame_allocator_.set_global();

    Maybe target = WebGPU::Texture::target(surface_);
    Maybe depth  = WebGPU::Texture::make({
         .width             = target->width(),
         .height            = target->height(),
         .format            = WebGPU::TextureFormat::Depth32F,
         .multisample_count = config_.multisample_count,
         .render            = true,
    });

    if (!target || !depth) {
      return;
    }

    WebGPU::TextureFormat target_view_format = WebGPU::TextureFormat::None;
    if (!WebGPU::is_srgb(target->format())) {
      target_view_format = WebGPU::to_srgb(target->format());
      if (target_view_format == WebGPU::TextureFormat::None) {
        LOG_ERR("Faile to render scene: %s", "Unsupported surface texture format");
        return;
      }
    } else {
      target_view_format = target->format();
    }

    Maybe target_view = WebGPU::TextureView::make(target.get(), {.format = target_view_format});
    Maybe depth_view  = WebGPU::TextureView::make(depth.get(), {});

    if (!target_view || !depth_view) {
      return;
    }

    WebGPU::RenderView render_view{};
    render_view.set_color(target_view.get());
    render_view.set_depth(depth_view.get());

    Maybe<WebGPU::Texture>     msaa      = {};
    Maybe<WebGPU::TextureView> msaa_view = {};
    if (config_.multisample_count > 1) {
      msaa = WebGPU::Texture::make({
          .width             = target->width(),
          .height            = target->height(),
          .format            = target->format(),
          .multisample_count = config_.multisample_count,
          .render            = true,
      });

      if (!msaa) {
        return;
      }

      msaa_view = WebGPU::TextureView::make(msaa.get(), {});

      if (!msaa_view) {
        return;
      }

      render_view.set_msaa(msaa_view.get());
    }

    Color4u8           clear_color = scene.background_color;
    WebGPU::RenderPass pass        = WebGPU::RenderPass::begin(render_view, {.clear_color = clear_color}).move();

    WebGPU::Buffer    camera_buf = make_camera_buf(scene.camera);
    WebGPU::Buffer    light_buf  = make_light_buf(scene.lights, scene.ambient_light);
    WebGPU::BindGroup bind0      = WebGPU::BindGroup::begin(GROUP0);
    bind0.uniform(0, camera_buf).uniform(1, light_buf);

    pass.set_bind_group(0, bind0);

    Vec<WebGPU::Buffer>      obj_buffers = {};
    Vec<WebGPU::TextureView> tex_views   = {};
    for (auto obj: scene.opaque_objects) {
      if (!is_valid(obj.shader)) {
        continue;
      }

      WebGPU::RenderPipeline &pipeline = shaders_[obj.shader.id].pipeline;
      pass.set_pipeline(pipeline);
      draw(pass, obj_buffers, tex_views, obj);
    }

    pass.submit();
    obj_buffers.clear();
    frame_allocator_.reset();
    Allocator::pop_global();
    surface_.present();
  }

  WebGPU::Buffer WebGPURenderer::make_camera_buf(const Camera &camera) const {
    WGSLCamera cam{};
    cam.position  = camera.transform.position;
    cam.view_proj = camera.view_matrix() * camera.projection_matrix(aspect_ratio_);

    WebGPU::Buffer buf = WebGPU::Buffer::make({.size = sizeof(WGSLCamera), .copy_dst = true, .uniform = true}).move();

    buf.write(&cam, sizeof(cam));
    return buf;
  }

  WebGPU::Buffer WebGPURenderer::make_material_buf(Color4u8 base_color, f32 metallic, f32 roughness,
                                                   f32 normal_scale) const {
    WGSLMaterial mat{};
    mat.base_color_factor = base_color.normalized();
    mat.metallic_factor   = metallic;
    mat.roughness_factor  = roughness;
    mat.normal_scale      = normal_scale;

    WebGPU::Buffer buf = WebGPU::Buffer::make({.size = sizeof(WGSLMaterial), .copy_dst = true, .uniform = true}).move();

    buf.write(&mat, sizeof(mat));
    return buf;
  }

  WebGPU::Buffer WebGPURenderer::make_object_buf(Mat4x4f model) const {
    WGSLObject obj{};
    obj.model = model;

    WebGPU::Buffer buf = WebGPU::Buffer::make({.size = sizeof(WGSLObject), .copy_dst = true, .uniform = true}).move();

    buf.write(&obj, sizeof(obj));
    return buf;
  }

  WebGPU::Buffer WebGPURenderer::make_light_buf(const Vec<Light> &lights, const AmbientLight &ambient) const {
    auto wgsl_lights = Vec<WGSLLight>(lights.len());
    for (Light light: lights) {
      if (light.type == LightType::Direct) {
        Vec3f direction = (Vec3f(0.0f, 0.0f, 1.0f) * light.transform.rotation).normalized();
        wgsl_lights.push(WGSLLight{
            .direction = direction,
            .kind      = LIGHT_KIND_DIRECT,
            .color     = light.direct.color.normalized(),
            .intensity = light.direct.intensity,
        });
      } else {
        wgsl_lights.push({
            .position  = light.transform.position,
            .range     = light.point.range,
            .kind      = LIGHT_KIND_POINT,
            .color     = light.point.color.normalized(),
            .intensity = light.point.intensity,
        });
      }
    }

    LightParams light_params = {};
    for (usize i = 0; i < light_params.lights.len() && i < wgsl_lights.len(); i++) {
      // TODO: sort based on distance to camera
      light_params.lights[i]   = wgsl_lights[i];
      light_params.light_count = i + 1;
    }

    light_params.ambient_color = ambient.color.normalized() * ambient.intensity;

    WebGPU::Buffer light_buf =
        WebGPU::Buffer::make({.size = sizeof(LightParams), .copy_dst = true, .uniform = true}).move();

    light_buf.write(&light_params, sizeof(light_params));
    return light_buf;
  }

  void WebGPURenderer::draw(WebGPU::RenderPass &pass, Vec<WebGPU::Buffer> &buf_vec, Vec<WebGPU::TextureView> &view_vec,
                            const RenderObject &object) {
    static WebGPU::Texture default_tex =
        WebGPU::Texture::white({.width = 1, .height = 1, .binding = true, .copy_dst = true}).move();

    static WebGPU::Sampler default_smpl = WebGPU::Sampler::make({}).move();

    if (!is_valid(object.mesh)) {
      return;
    }

    WebGPU::Buffer  &vertex        = meshes_[object.mesh.id].vertex;
    WebGPU::Texture *color_tex     = nullptr;
    WebGPU::Sampler *color_smpl    = nullptr;
    WebGPU::Texture *roughness_tex = nullptr;
    WebGPU::Texture *metallic_tex  = nullptr;

    if (is_valid(object.color_texture) && is_valid(object.color_sampler)) {
      color_tex  = &textures_[object.color_texture.id].texture;
      color_smpl = &samplers_[object.color_sampler.id].sampler;
    } else {
      color_tex  = &default_tex;
      color_smpl = &default_smpl;
    }

    if (is_valid(object.roughness_texture) && is_valid(object.roughness_sampler)) {
      roughness_tex = &textures_[object.roughness_texture.id].texture;
    } else {
      roughness_tex = &default_tex;
    }

    if (is_valid(object.metallic_texture) && is_valid(object.metallic_sampler)) {
      metallic_tex = &textures_[object.metallic_texture.id].texture;
    } else {
      metallic_tex = &default_tex;
    }

    WebGPU::TextureView color_view     = WebGPU::TextureView::make(*color_tex, {}).move();
    WebGPU::TextureView roughness_view = WebGPU::TextureView::make(*roughness_tex, {}).move();
    WebGPU::TextureView metallic_view  = WebGPU::TextureView::make(*metallic_tex, {}).move();

    WebGPU::Buffer obj_buf = make_object_buf(object.transform);
    WebGPU::Buffer mat_buf = make_material_buf(object.color, object.metallic, object.roughness, 0.0f);

    WebGPU::BindGroup bind1 = WebGPU::BindGroup::begin(GROUP1);
    bind1.uniform(0, mat_buf)
        .sampler(1, *color_smpl)
        .texture(2, color_view)
        .texture(3, roughness_view)
        .texture(4, metallic_view);

    WebGPU::BindGroup bind2 = WebGPU::BindGroup::begin(GROUP2).uniform(0, obj_buf);

    pass.set_bind_group(1, bind1).set_bind_group(2, bind2).set_vertex_buffer(0, vertex).draw(vertex.size() /
                                                                                             VERTEX_LAYOUT.stride());

    buf_vec.push(std::move(obj_buf));
    buf_vec.push(std::move(mat_buf));
    view_vec.push(std::move(color_view));
    view_vec.push(std::move(roughness_view));
    view_vec.push(std::move(metallic_view));
  }

} // namespace Flock::Graphics
