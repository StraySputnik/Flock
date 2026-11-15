#include "graphics/sokol/sokol.hpp"

#include <webgpu/webgpu.h>

#include "sokol_gfx.h"
#include "debug/log.hpp"
#include "graphics/sokol/wgpu.hpp"

namespace Flock::Graphics::Sokol {
  static bool sokol_initialized = false;

  static sg_pixel_format wgpu_to_sg_format(const i32 format) {
    switch (format) {
      case WGPUTextureFormat_BGRA8Unorm: return SG_PIXELFORMAT_BGRA8;
      case WGPUTextureFormat_RGBA8Unorm: return SG_PIXELFORMAT_RGBA8;
      default: return SG_PIXELFORMAT_NONE;
    }
  }

  static sg_cull_mode to_sg_cull_mode(const CullMode mode) {
    switch (mode) {
      case CullMode::FrontFace: return SG_CULLMODE_FRONT;
      case CullMode::BackFace: return SG_CULLMODE_BACK;
      default: return SG_CULLMODE_NONE;
    }
  }

  static sg_face_winding to_sg_face_winding(const FaceWinding winding) {
    switch (winding) {
      case FaceWinding::CCW: return SG_FACEWINDING_CCW;
      case FaceWinding::CW: return SG_FACEWINDING_CW;
      default: return SG_FACEWINDING_CCW;
    }
  }

  static sg_compare_func to_sg_compare(const CompareMode mode) {
    switch (mode) {
      case CompareMode::Always: return SG_COMPAREFUNC_ALWAYS;
      case CompareMode::Never: return SG_COMPAREFUNC_NEVER;
      case CompareMode::Less: return SG_COMPAREFUNC_LESS;
      case CompareMode::LEqual: return SG_COMPAREFUNC_LESS_EQUAL;
      case CompareMode::Greater: return SG_COMPAREFUNC_GREATER;
      case CompareMode::GEqual: return SG_COMPAREFUNC_GREATER_EQUAL;
      case CompareMode::Equal: return SG_COMPAREFUNC_EQUAL;
      case CompareMode::NEqual: return SG_COMPAREFUNC_NOT_EQUAL;
      default: return SG_COMPAREFUNC_LESS_EQUAL;
    }
  }

  static sg_filter to_sg_filter(const FilterMode mode) {
    switch (mode) {
      case FilterMode::Nearest: return SG_FILTER_NEAREST;
      default: return SG_FILTER_LINEAR;
    }
  }

  static sg_wrap to_sg_wrap(const WrapMode mode) {
    switch (mode) {
      case WrapMode::Repeat: return SG_WRAP_REPEAT;
      case WrapMode::Clamp: return SG_WRAP_CLAMP_TO_EDGE;
      case WrapMode::Mirror: return SG_WRAP_MIRRORED_REPEAT;
      default: return SG_WRAP_REPEAT;
    }
  }

  static void sokol_renderer_log(
    const char *tag,              // always "sg"
    uint32_t    log_level,        // 0=panic, 1=error, 2=warning, 3=info
    uint32_t    log_item_id,      // SG_LOGITEM_*
    const char *message_or_null,  // a message string, may be nullptr in release mode
    uint32_t    line_nr,          // line number in sokol_gfx.h
    const char *filename_or_null, // source filename, may be nullptr in release mode
    void *      user_data
  ) {
    if (message_or_null == nullptr) {
      return;
    }

    Debug::Logger &logger = Debug::Logger::get_or_create("Sokol", {});

    switch (log_level) {
      case 0:
        logger.log_ftl("%s", message_or_null);
        PANIC();
        break;
      case 1:
        logger.log_err("%s", message_or_null);
        break;
      case 2:
        logger.log_wrn("%s", message_or_null);
        break;
      case 3:
        logger.log_inf("%s", message_or_null);
        break;
      default:
        break;
    }
  }

  Maybe<Context> create_ctx(WGPU::Context &wgpu_ctx, u8 default_sample_count) {
    if (sokol_initialized) {
      return {};
    }

    const sg_desc desc = {
      .logger      = sg_logger{.func = sokol_renderer_log},
      .environment = {
        .defaults = {
          .color_format = wgpu_to_sg_format(wgpu_ctx.color_format),
          .depth_format = SG_PIXELFORMAT_DEPTH,
          .sample_count = default_sample_count,
        },
        .wgpu = {.device = wgpu_ctx.device},
      }
    };

    sg_setup(&desc);
    if (!sg_isvalid()) {
      return {};
    }

    sokol_initialized = true;
    return Context{.wgpu_ctx = &wgpu_ctx, .default_sample_count = default_sample_count};
  }

  void release_ctx(Context &ctx) {
    if (!sokol_initialized) {
      return;
    }

    for (usize i = 0; i < ctx.meshes_.len(); i++) {
      const auto &mesh     = ctx.meshes_[i];
      auto        resource = Resource<Graphics::Mesh>{.id = ResourceID(i), .version = mesh.version};

      unload_mesh(ctx, resource);
    }

    for (usize i = 0; i < ctx.textures_.len(); i++) {
      const auto &texture  = ctx.textures_[i];
      auto        resource = Resource<Graphics::Texture2D>{.id = ResourceID(i), .version = texture.version};

      unload_texture(ctx, resource);
    }

    for (usize i = 0; i < ctx.materials_.len(); i++) {
      const auto &pipeline = ctx.materials_[i];
      auto        resource = Resource<Graphics::Material>{.id = ResourceID(i), .version = pipeline.version};

      unload_material(ctx, resource);
    }

    sokol_initialized = false;
    ctx               = {};
    sg_shutdown();
  }

  Maybe<Resource<Graphics::Material>> upload_material(
    Context &                 ctx,
    const Graphics::Material &material,
    const String &            shader_source,
    HashMap<String, Image *>  images
  ) {
    if (!sokol_initialized) {
      return {};
    }

    sg_shader_desc shader_desc    = {};
    shader_desc.vertex_func       = {.source = shader_source.c_str(), .entry = "vs_main"};
    shader_desc.fragment_func     = {.source = shader_source.c_str(), .entry = "fs_main"};
    shader_desc.uniform_blocks[0] = {
      .stage                 = SG_SHADERSTAGE_VERTEX,
      .size                  = sizeof(VSParams),
      .wgsl_group0_binding_n = 0,
    };

    const sg_shader sg_shader = sg_make_shader(&shader_desc);

    if (sg_query_shader_state(sg_shader) == SG_RESOURCESTATE_FAILED) {
      return {};
    }

    sg_pipeline_desc pipeline_desc = {};
    pipeline_desc.shader           = sg_shader;

    pipeline_desc.layout.attrs[0] = {.buffer_index = 0, .format = SG_VERTEXFORMAT_FLOAT3};
    pipeline_desc.layout.attrs[1] = {.buffer_index = 1, .format = SG_VERTEXFORMAT_FLOAT3};
    pipeline_desc.layout.attrs[2] = {.buffer_index = 2, .format = SG_VERTEXFORMAT_FLOAT2};

    pipeline_desc.cull_mode    = to_sg_cull_mode(material.cull_mode);
    pipeline_desc.face_winding = to_sg_face_winding(material.face_winding);
    pipeline_desc.index_type   = SG_INDEXTYPE_UINT32;

    pipeline_desc.depth = {
      .pixel_format  = SG_PIXELFORMAT_DEPTH,
      .compare       = to_sg_compare(material.depth_compare),
      .write_enabled = material.depth_write,
    };

    pipeline_desc.colors[0].pixel_format = wgpu_to_sg_format(ctx.wgpu_ctx->color_format);
    pipeline_desc.sample_count           = ctx.default_sample_count;
    const sg_pipeline sg_pipeline        = sg_make_pipeline(&pipeline_desc);

    if (sg_query_pipeline_state(sg_pipeline) == SG_RESOURCESTATE_FAILED) {
      return {};
    }

    Material * mat = nullptr;
    ResourceID id  = INVALID_RESOURCE_ID;

    if (!ctx.materials_free_list_.is_empty()) {
      id = ctx.materials_free_list_.pop();
      ctx.materials_[id].version++;
      mat = &ctx.materials_[id];
    } else {
      id = ctx.materials_.len();
      ctx.materials_.push({});
      mat = ctx.materials_.last();
    }

    mat->pipeline = sg_pipeline.id;
    mat->shader   = sg_shader.id;

    for (usize i = 0; i < mat->textures.len() && i < material.textures.len(); i++) {
      if (!images[material.textures[i].image_path]) {
        continue;
      }

      auto res = upload_texture(ctx, *images[material.textures[i].image_path], material.textures[i].sampler);
      if (!res) {
        continue;
      }

      mat->textures[i] = res.move();
    }

    return Resource<Graphics::Material>{.id = id, .version = mat->version};
  }

  Maybe<Resource<Graphics::Mesh>> upload_mesh(Context &ctx, const Graphics::Mesh &mesh) {
    if (!sokol_initialized) {
      return {};
    }

    sg_buffer_desc vert_desc{};
    sg_buffer_desc norm_desc{};
    sg_buffer_desc texcoord_desc{};
    sg_buffer_desc idx_desc{};

    vert_desc.data              = sg_range{.ptr = mesh.vertices.ptr(), .size = mesh.vertices.size()};
    norm_desc.data              = sg_range{.ptr = mesh.normals.ptr(), .size = mesh.normals.size()};
    texcoord_desc.data          = sg_range{.ptr = mesh.tex_coords.ptr(), .size = mesh.tex_coords.size()};
    idx_desc.data               = sg_range{.ptr = mesh.indices.ptr(), .size = mesh.indices.size()};
    idx_desc.usage.index_buffer = true;

    sg_buffer vert_buf     = sg_make_buffer(vert_desc);
    sg_buffer norm_buf     = sg_make_buffer(norm_desc);
    sg_buffer texcoord_buf = sg_make_buffer(texcoord_desc);
    sg_buffer idx_buf      = sg_make_buffer(idx_desc);

    if (
      sg_query_buffer_state(vert_buf) == SG_RESOURCESTATE_FAILED ||
      sg_query_buffer_state(norm_buf) == SG_RESOURCESTATE_FAILED ||
      sg_query_buffer_state(texcoord_buf) == SG_RESOURCESTATE_FAILED ||
      sg_query_buffer_state(idx_buf) == SG_RESOURCESTATE_FAILED
    ) {
      sg_destroy_buffer(vert_buf);
      sg_destroy_buffer(norm_buf);
      sg_destroy_buffer(texcoord_buf);
      sg_destroy_buffer(idx_buf);
      return {};
    }

    Mesh *     m  = nullptr;
    ResourceID id = INVALID_RESOURCE_ID;

    if (!ctx.meshes_free_list_.is_empty()) {
      id = ctx.meshes_free_list_.pop();
      ctx.meshes_[id].version++;
      m = &ctx.meshes_[id];
    } else {
      id = ctx.meshes_.len();
      ctx.meshes_.push({});
      m = ctx.meshes_.last();
    }

    m->vert_buf     = vert_buf.id;
    m->norm_buf     = norm_buf.id;
    m->texcoord_buf = texcoord_buf.id;
    m->idx_buf      = idx_buf.id;
    m->idx_count    = u32(mesh.indices.len());

    return Resource<Graphics::Mesh>{.id = id, .version = m->version};
  }

  Maybe<Resource<Graphics::Texture2D>> upload_texture(Context &ctx, const Image &image, const Sampler &sampler) {
    if (!sokol_initialized) {
      return {};
    }

    sg_image_desc img_desc = {};
    img_desc.data = sg_image_data{.mip_levels = {sg_range{.ptr = image.pixels.ptr(), .size = image.pixels.size()}}};
    img_desc.width = i32(image.width);
    img_desc.height = i32(image.height);

    const sg_image sg_image = sg_make_image(&img_desc);
    if (sg_query_image_state(sg_image) == SG_RESOURCESTATE_FAILED) {
      return {};
    }

    sg_sampler_desc sampler_desc = {};
    sampler_desc.wrap_u          = to_sg_wrap(sampler.wrap_mode);
    sampler_desc.wrap_v          = to_sg_wrap(sampler.wrap_mode);
    sampler_desc.min_filter      = to_sg_filter(sampler.min_filter);
    sampler_desc.mag_filter      = to_sg_filter(sampler.mag_filter);
    sampler_desc.mipmap_filter   = to_sg_filter(sampler.mipmap_filter);

    const sg_sampler sg_sampler = sg_make_sampler(&sampler_desc);
    if (sg_query_sampler_state(sg_sampler) == SG_RESOURCESTATE_FAILED) {
      sg_destroy_image(sg_image);
      return {};
    }

    Texture2D *tex = nullptr;
    ResourceID id  = INVALID_RESOURCE_ID;

    if (!ctx.textures_free_list_.is_empty()) {
      id = ctx.textures_free_list_.pop();
      ctx.textures_[id].version++;
      tex = &ctx.textures_[id];
    } else {
      id = ctx.textures_.len();
      ctx.textures_.push({});
      tex = ctx.textures_.last();
    }

    tex->image   = sg_image.id;
    tex->sampler = sg_sampler.id;

    return Resource<Graphics::Texture2D>{.id = id, .version = tex->version};
  }

  void unload_material(Context &ctx, Resource<Graphics::Material> &material) {
    if (material.id >= ctx.materials_.len() || material.id == INVALID_RESOURCE_ID) {
      return;
    }

    if (material.version != ctx.materials_[material.id].version) {
      return;
    }

    sg_destroy_pipeline(sg_pipeline{.id = ctx.materials_[material.id].pipeline});
    sg_destroy_shader(sg_shader{.id = ctx.materials_[material.id].shader});

    for (auto &tex: ctx.materials_[material.id].textures) {
      unload_texture(ctx, tex);
    }

    ctx.materials_[material.id] = {};
    material                    = {};
  }

  void unload_mesh(Context &ctx, Resource<Graphics::Mesh> &mesh) {
    if (mesh.id >= ctx.meshes_.len() || mesh.id == INVALID_RESOURCE_ID) {
      return;
    }

    if (mesh.version != ctx.meshes_[mesh.id].version) {
      return;
    }

    sg_destroy_buffer(sg_buffer{.id = ctx.meshes_[mesh.id].vert_buf});
    sg_destroy_buffer(sg_buffer{.id = ctx.meshes_[mesh.id].norm_buf});
    sg_destroy_buffer(sg_buffer{.id = ctx.meshes_[mesh.id].texcoord_buf});
    sg_destroy_buffer(sg_buffer{.id = ctx.meshes_[mesh.id].idx_buf});

    ctx.meshes_[mesh.id] = {};
    mesh                 = {};
  }

  void unload_texture(Context &ctx, Resource<Graphics::Texture2D> &texture) {
    if (texture.id >= ctx.textures_.len() || texture.id == INVALID_RESOURCE_ID) {
      return;
    }

    if (texture.version != ctx.textures_[texture.id].version) {
      return;
    }

    sg_destroy_image(sg_image{.id = ctx.textures_[texture.id].image});
    sg_destroy_sampler(sg_sampler{.id = ctx.textures_[texture.id].sampler});

    ctx.textures_[texture.id] = {};
    texture                   = {};
  }

  void begin_pass(Context &ctx, PassConfig config) {
    auto [r, g, b, a] = config.clear_color.normalized();
    bool msaa         = config.sample_count > 1;

    sg_pass pass{};
    pass.action.colors[0] = {
      .load_action  = SG_LOADACTION_CLEAR,
      .store_action = msaa ? SG_STOREACTION_DONTCARE : SG_STOREACTION_STORE,
      .clear_value  = {.r = r, .g = g, .b = b, .a = a},
    };

    pass.swapchain.width                   = config.width;
    pass.swapchain.height                  = config.height;
    pass.swapchain.sample_count            = config.sample_count;
    pass.swapchain.color_format            = wgpu_to_sg_format(ctx.wgpu_ctx->color_format);
    pass.swapchain.depth_format            = SG_PIXELFORMAT_DEPTH;
    pass.swapchain.wgpu.render_view        = msaa ? config.msaa_target_view : config.surface_texture_view;
    pass.swapchain.wgpu.resolve_view       = msaa ? config.surface_texture_view : nullptr;
    pass.swapchain.wgpu.depth_stencil_view = config.depth_target_view;

    sg_begin_pass(&pass);
  }

  void draw(
    Context &                           ctx,
    Resource<Graphics::Mesh>            mesh,
    const Resource<Graphics::Material> &material,
    const VSParams &                    params
  ) {
    const auto &msh = ctx.meshes_[mesh.id];
    const auto &mat = ctx.materials_[material.id];

    sg_apply_pipeline(sg_pipeline{.id = mat.pipeline});

    sg_bindings bindings       = {};
    bindings.vertex_buffers[0] = {.id = msh.vert_buf};
    bindings.vertex_buffers[1] = {.id = msh.norm_buf};
    bindings.vertex_buffers[2] = {.id = msh.texcoord_buf};
    bindings.index_buffer      = {.id = msh.idx_buf};
    sg_apply_bindings(&bindings);

    sg_apply_uniforms(0, SG_RANGE(params));

    sg_draw(0, i32(msh.idx_count), 1);
  }

  bool end_pass(Context &ctx) {
    sg_end_pass();
    sg_commit();

    return true;
  }
}
