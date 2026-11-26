#include "asset/asset.hpp"
#include "asset/loader.hpp"
#include "graphics/webgpu/webgpu.hpp"
#include "platform/sdl_window.hpp"
#include "SDL3/SDL_time.h"

using namespace Flock;
using namespace Flock::Graphics::WebGPU;

namespace {
  struct VSParams {
    Matrix4f mvp = {};
  };

  struct FSParams {
    Vector4f color = {};
  };
}

const VertexLayout VERT_LAYOUT = VertexLayout::begin()
    .push(0, VertexFormat::Float32x3)
    .push(1, VertexFormat::Float32x3)
    .push(2, VertexFormat::Float32x2);

const BindGroupLayout GROUP0 = BindGroupLayout::begin()
    .vs_uniform(0, sizeof(VSParams))
    .fs_uniform(1, sizeof(FSParams))
    .texture_2d(2)
    .sampler(3);

i32 main() {
  AssetLoader loader = AssetLoader::create("../../assets").move();
  Shader *    shader = loader.resolve(Asset::get<Shader>("shader.wgsl"));
  Mesh *      mesh   = loader.resolve(Asset::get<Mesh>("cube.obj"));
  Image *     image  = loader.resolve(Asset::get<Image>("checkerboard.png"));

  Image mipmap0 = image->generate_mipmap(0);
  Image mipmap1 = image->generate_mipmap(1);
  Image mipmap2 = image->generate_mipmap(2);
  Image mipmap3 = image->generate_mipmap(3);

  Vec<f32> vertex_data = Vec<f32>::with_capacity(mesh->indices.len() * 8);
  for (auto idx: mesh->indices) {
    vertex_data.push(mesh->vertices[idx].x);
    vertex_data.push(mesh->vertices[idx].y);
    vertex_data.push(mesh->vertices[idx].z);
    vertex_data.push(mesh->normals[idx].x);
    vertex_data.push(mesh->normals[idx].y);
    vertex_data.push(mesh->normals[idx].z);
    vertex_data.push(mesh->tex_coords[idx].x);
    vertex_data.push(mesh->tex_coords[idx].y);
  }

  SDLWindow window = SDLWindow::create({
    .width  = 64 * 15,
    .height = 48 * 15,
  }).move();

  Surface surface = Surface::create(
    window, {
      .width        = window.width(),
      .height       = window.height(),
      .present_mode = PresentMode::Mailbox,
    }
  ).move();

  RenderPipeline pipeline = RenderPipeline::compile({
    .wgsl_source       = shader->source,
    .vertex_layout     = VERT_LAYOUT,
    .bind_group0       = GROUP0,
    .multisample_count = 4,
  }).move();

  Buffer vertex = Buffer::create({
    .size   = vertex_data.size(),
    .vertex = true,
  }).move();

  Buffer vs_uniform_buf = Buffer::create({
    .size    = sizeof(VSParams),
    .uniform = true,
  }).move();

  Buffer fs_uniform_buf = Buffer::create({
    .size    = sizeof(FSParams),
    .uniform = true,
  }).move();

  Texture2D texture = Texture2D::create({
    .width           = image->width,
    .height          = image->height,
    .mip_level_count = 4,
    .binding         = true,
    .copy_dst        = true,
  }).move();

  Sampler sampler = Sampler::create({
    .mag_filter      = FilterMode::Linear,
    .mip_level_count = 4,
  }).move();

  vertex.write(vertex_data.ptr(), vertex_data.size());
  texture.write(
    mipmap0.pixels.ptr(), {
      .pixel_count = mipmap0.width * mipmap0.height, .pixels_per_row = mipmap0.width, .mip_level = 0
    }
  );
  texture.write(
    mipmap1.pixels.ptr(), {
      .pixel_count = mipmap1.width * mipmap1.height, .pixels_per_row = mipmap1.width, .mip_level = 1
    }
  );
  texture.write(
    mipmap2.pixels.ptr(), {
      .pixel_count = mipmap2.width * mipmap2.height, .pixels_per_row = mipmap2.width, .mip_level = 2
    }
  );
  texture.write(
    mipmap3.pixels.ptr(), {
      .pixel_count = mipmap3.width * mipmap3.height, .pixels_per_row = mipmap3.width, .mip_level = 3
    }
  );

  u16 w            = window.width();
  u16 h            = window.height();
  f32 aspect_ratio = f32(w) / f32(h);
  f32 y_rot        = 35.0f;

  i64 time_ns = 0;
  SDL_GetCurrentTime(&time_ns);

  while (!window.should_close()) {
    i64 current = 0;
    SDL_GetCurrentTime(&current);
    f32 dt_ns = current - time_ns;
    f32 dt    = dt_ns / 1'000'000'000.0f;
    time_ns   = current;

    auto events = SDL::poll_events();
    window.consume_events(events);

    if (window.width() != w || window.height() != h) {
      surface.configure({.width = window.width(), .height = window.height()});
      w = window.width();
      h = window.height();
    }

    Matrix4f mvp =
        Matrix4f::rotation_y(y_rot) *
        Matrix4f::rotation_x(-20.0f) *
        Matrix4f::translation(0.0, 0.0, 2.0) *
        Matrix4f::perspective(60.0f, aspect_ratio, 0.1f, 10.0f);

    VSParams vs_params{
      .mvp = mvp,
    };

    FSParams fs_params{
      .color = Color4u8::rgba(100, 100, 100, 255).normalized()
    };

    vs_uniform_buf.write(&vs_params, sizeof(vs_params));
    fs_uniform_buf.write(&fs_params, sizeof(fs_params));

    RenderView render_view = RenderView::from_surface(surface, {.multisample_count = 4}).move();
    RenderPass pass        = RenderPass::begin(render_view, {.clear_color = Color4u8::rgba(5, 5, 5, 255)}).move();
    BindGroup  bind        = BindGroup::begin(GROUP0);

    bind.uniform(0, vs_uniform_buf)
        .uniform(1, fs_uniform_buf)
        .texture_2d(2, texture)
        .sampler(3, sampler);

    pass.set_pipeline(pipeline)
        .set_vertex_buffer(0, vertex)
        .set_bind_group(0, bind)
        .draw(vertex_data.len() / 8)
        .submit();

    surface.present();
    y_rot += dt * 30.0f;

    String name = "Flock";
    name.push_str(" | FPS: ");
    name.push_str(to_string(i32(1.0f / dt)));
    window.rename(name);
  }
}
