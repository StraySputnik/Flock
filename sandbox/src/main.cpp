#include "graphics/webgpu/webgpu.hpp"
#include "platform/sdl_window.hpp"

using namespace Flock;
using namespace Flock::Graphics;
using namespace Flock::Graphics::WebGPU;

static constexpr auto SHADER = R"(
struct VSIn {
  @location(0) pos: vec3f
}

struct VSOut {
  @builtin(position) pos : vec4f,
}

@vertex
fn vs_main(in : VSIn) -> VSOut {
  var vs_out : VSOut;
  vs_out.pos = vec4f(in.pos, 1.0);
  return vs_out;
}

@fragment
fn fs_main(in : VSOut) -> @location(0) vec4f {
  return in.pos;
}
)";

static constexpr f32 VERTEX_DATA[] = {
  // x     y     z
  -0.5, -0.5, +0.5,
  +0.5, -0.5, +0.5,
  +0.5, +0.5, +0.5,
  -0.5, +0.5, +0.5,
};

static constexpr i32 INDEX_DATA[] = {
  0, 1, 2,
  0, 2, 3,
};

i32 main() {
  SDLWindow window = SDLWindow::create({
    .width  = 640,
    .height = 480,
  }).move();

  Surface surface = Surface::create(
    window, {
      .width        = window.width(),
      .height       = window.height(),
      .present_mode = PresentMode::Mailbox,
    }
  ).move();

  VertexLayout layout{};
  layout.push(0, VertexFormat::Float32x3);

  RenderPipeline pipeline = RenderPipeline::compile({
    .wgsl_source   = SHADER,
    .vertex_layout = layout,
  }).move();

  Buffer vertex = Buffer::create({
    .size   = sizeof(VERTEX_DATA),
    .vertex = true,
  }).move();

  Buffer index = Buffer::create({
    .size  = sizeof(INDEX_DATA),
    .index = true,
  }).move();

  Buffer mvp_uniform = Buffer::create({
    .size    = sizeof(Matrix4f),
    .uniform = true,
  }).move();

  f32      aspect_ratio = f32(window.width()) / f32(window.height());
  Matrix4f mvp          = Matrix4f::rotation(25.0, 25.0, 0.0) * Matrix4f::perspective(60.0, aspect_ratio, 0.1, 100.0);

  vertex.write(VERTEX_DATA, sizeof(VERTEX_DATA));
  index.write(INDEX_DATA, sizeof(INDEX_DATA));
  mvp_uniform.write(&mvp, sizeof(mvp));

  while (!window.should_close()) {
    auto events = SDL::poll_events();
    window.consume_events(events);

    RenderView render_view = RenderView::from_surface(surface).move();
    RenderPass pass        = RenderPass::begin(render_view, {.clear_color = Color4u8::rgba(10, 10, 10, 255)}).move();
    pass.set_pipeline(pipeline)
        .set_vertex_buffer(0, vertex)
        .set_index_buffer(index, IndexFormat::Uint32)
        .draw_indexed(6)
        .submit();

    surface.present();
  }
}
