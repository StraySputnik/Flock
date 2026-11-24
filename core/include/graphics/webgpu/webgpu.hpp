#pragma once

#include "common.hpp"
#include "maybe.hpp"
#include "math/color.hpp"
#include "platform/window.hpp"

namespace Flock::Graphics::WebGPU {
  enum class PresentMode : u8 {
    FIFO      = 0x00000001,
    Immediate = 0x00000003,
    Mailbox   = 0x00000004,
  };

  enum class ColorFormat : u8 {
    RGBA8 = 0x00000017,
    BGRA8 = 0x0000001C,
  };

  enum class AlphaMode : u8 {
    Auto          = 0x00000000,
    Opaque        = 0x00000001,
    Premultiplied = 0x00000002,
  };

  enum class FaceWinding : u8 {
    CCW = 0x00000001,
    CW  = 0x00000002,
  };

  enum class CullMode : u8 {
    None  = 0x00000001,
    Front = 0x00000002,
    Back  = 0x00000003,
  };

  enum class BlendFactor : u16 {
    Zero              = 0x00000001,
    One               = 0x00000002,
    Src               = 0x00000003,
    OneMinusSrc       = 0x00000004,
    SrcAlpha          = 0x00000005,
    OneMinusSrcAlpha  = 0x00000006,
    Dst               = 0x00000007,
    OneMinusDst       = 0x00000008,
    DstAlpha          = 0x00000009,
    OneMinusDstAlpha  = 0x0000000A,
    SrcAlphaSaturated = 0x0000000B,
  };

  enum class BlendOperation : u8 {
    Add = 0x00000001,
    Sub = 0x00000002,
    Min = 0x00000004,
    Max = 0x00000005,
  };

  enum class PrimitiveTopology : u8 {
    PointList     = 0x00000001,
    LineList      = 0x00000002,
    LineStrip     = 0x00000003,
    TriangleList  = 0x00000004,
    TriangleStrip = 0x00000005,
  };

  enum class VertexFormat : u8 {
    Uint8     = 0x00000001,
    Uint8x2   = 0x00000002,
    Uint8x4   = 0x00000003,
    Sint8     = 0x00000004,
    Sint8x2   = 0x00000005,
    Sint8x4   = 0x00000006,
    Uint16    = 0x0000000D,
    Uint16x2  = 0x0000000E,
    Uint16x4  = 0x0000000F,
    Sint16    = 0x00000010,
    Sint16x2  = 0x00000011,
    Sint16x4  = 0x00000012,
    Float16   = 0x00000019,
    Float16x2 = 0x0000001A,
    Float16x4 = 0x0000001B,
    Float32   = 0x0000001C,
    Float32x2 = 0x0000001D,
    Float32x3 = 0x0000001E,
    Float32x4 = 0x0000001F,
    Uint32    = 0x00000020,
    Uint32x2  = 0x00000021,
    Uint32x3  = 0x00000022,
    Uint32x4  = 0x00000023,
    Sint32    = 0x00000024,
    Sint32x2  = 0x00000025,
    Sint32x3  = 0x00000026,
    Sint32x4  = 0x00000027,
  };

  enum class IndexFormat : u8 {
    Uint16 = 0x00000001,
    Uint32 = 0x00000002,
  };

  enum class ShaderStage : u8 {
    None     = 0x0000000000000000,
    Vertex   = 0x0000000000000001,
    Fragment = 0x0000000000000002,
    Compute  = 0x0000000000000004,
  };

  enum class BufferBindingType : u8 {
    Uniform         = 0x00000002,
    Storage         = 0x00000003,
    ReadOnlyStorage = 0x00000004,
  };

  struct FLK_API BlendMode {
    BlendFactor    src = BlendFactor::SrcAlpha;
    BlendFactor    dst = BlendFactor::OneMinusSrcAlpha;
    BlendOperation op  = BlendOperation::Add;
  };

  struct FLK_API BlendConfig {
    BlendMode color = {.src = BlendFactor::SrcAlpha, .dst = BlendFactor::OneMinusSrcAlpha, .op = BlendOperation::Add};
    BlendMode alpha = {.src = BlendFactor::One, .dst = BlendFactor::Zero, .op = BlendOperation::Add};
  };

  struct FLK_API WriteMask {
    bool r = true;
    bool g = true;
    bool b = true;
    bool a = true;
  };

  struct FLK_API LoadConfig {
    bool color_attach = true;
    bool depth_attach = true;
  };

  struct FLK_API StoreConfig {
    bool color_attach = true;
    bool depth_attach = true;
  };

  struct FLK_API VertexAttribute {
    usize        offset          = 0;
    usize        shader_location = 0;
    VertexFormat format          = VertexFormat::Float32;
  };

  struct FLK_API VertexLayout {
    Vec<VertexAttribute> attributes = {};

    VertexLayout &push(usize shader_location, VertexFormat format);
    usize         stride() const;
  };

  struct FLK_API BufferBindingLayout {
    usize             min_binding_size = 16;
    BufferBindingType type             = BufferBindingType::Uniform;
  };

  struct FLK_API SamplerBindingLayout {
  };

  struct FLK_API TextureBindingLayout {
  };

  struct FLK_API Binding {
    usize                binding    = 0;
    ShaderStage          visibility = ShaderStage::None;
    BufferBindingLayout  buffer;
    SamplerBindingLayout sampler;
    TextureBindingLayout texture;
  };

  struct FLK_API SurfaceConfig {
    u16         width        = 0;
    u16         height       = 0;
    PresentMode present_mode = PresentMode::FIFO;
    ColorFormat color_format = ColorFormat::RGBA8;
    AlphaMode   alpha_mode   = AlphaMode::Auto;
  };

  class FLK_API Surface {
    inline static usize surface_count_  = 0;
    void *              webgpu_surface_ = nullptr;

  public:
    static Maybe<Surface> create(const Window &window, SurfaceConfig config);

    Surface()                     = default;
    Surface(const Surface &other) = delete;
    Surface(Surface &&other) noexcept;
    Surface &operator=(const Surface &other) = delete;
    Surface &operator=(Surface &&other) noexcept;
    ~Surface();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;

    void configure(SurfaceConfig config) const;
    void present() const;
  };

  struct FLK_API RenderPipelineConfig {
    String            wgsl_source       = "";
    String            vs_entry          = "vs_main";
    String            fs_entry          = "fs_main";
    Vec<Binding>      bindings          = {};
    VertexLayout      vertex_layout     = {};
    PrimitiveTopology topology          = PrimitiveTopology::TriangleList;
    FaceWinding       winding           = FaceWinding::CCW;
    CullMode          cull_mode         = CullMode::None;
    ColorFormat       color_format      = ColorFormat::RGBA8;
    BlendConfig       blend             = {};
    WriteMask         write_mask        = {};
    u8                multisample_count = 1;
  };

  class FLK_API RenderPipeline {
    void *webgpu_pipeline_ = nullptr;

  public:
    static Maybe<RenderPipeline> compile(RenderPipelineConfig config);

    RenderPipeline()                            = default;
    RenderPipeline(const RenderPipeline &other) = delete;
    RenderPipeline(RenderPipeline &&other) noexcept;
    RenderPipeline &operator=(const RenderPipeline &other) = delete;
    RenderPipeline &operator=(RenderPipeline &&other) noexcept;
    ~RenderPipeline();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;
  };

  struct FLK_API BufferConfig {
    usize size     = 0;
    bool  copy_dst = true;
    bool  copy_src = false;
    bool  vertex   = false;
    bool  index    = false;
    bool  uniform  = false;
  };

  class FLK_API Buffer {
    void *       webgpu_buffer_ = nullptr;
    BufferConfig config_;

  public:
    static Maybe<Buffer> create(BufferConfig config);

    Buffer()                    = default;
    Buffer(const Buffer &other) = delete;
    Buffer(Buffer &&other) noexcept;
    Buffer &operator=(const Buffer &other) = delete;
    Buffer &operator=(Buffer &&other) noexcept;
    ~Buffer();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;

    bool is_writable() const;
    bool is_readable() const;
    bool is_vertex() const;
    bool is_index() const;
    bool is_uniform() const;
    void write(const void *data, usize size, usize offset = 0) const;
  };

  class FLK_API RenderView {
    void *webgpu_texture_ = nullptr;
    void *webgpu_view_    = nullptr;

  public:
    static Maybe<RenderView> from_surface(const Surface &surface);

    RenderView()                        = default;
    RenderView(const RenderView &other) = delete;
    RenderView(RenderView &&other) noexcept;
    RenderView &operator=(const RenderView &other) = delete;
    RenderView &operator=(RenderView &&other) noexcept;
    ~RenderView();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;
  };

  struct FLK_API RenderPassConfig {
    Color4u8    clear_color = Color4u8::black();
    LoadConfig  load        = {};
    StoreConfig store       = {};
  };

  class FLK_API RenderPass {
    void *webgpu_command_encoder_     = nullptr;
    void *webgpu_render_pass_encoder_ = nullptr;

  public:
    static Maybe<RenderPass> begin(const RenderView &view, RenderPassConfig config);

    RenderPass()                        = default;
    RenderPass(const RenderPass &other) = delete;
    RenderPass(RenderPass &&other) noexcept;
    RenderPass &operator=(const RenderPass &other) = delete;
    RenderPass &operator=(RenderPass &&other) noexcept;
    ~RenderPass();

    void release();
    bool is_valid() const;

    RenderPass &set_pipeline(const RenderPipeline &pipeline);
    RenderPass &set_vertex_buffer(usize slot, const Buffer &buffer);
    RenderPass &set_index_buffer(const Buffer &buffer, IndexFormat format);
    RenderPass &draw(usize vertex_count, usize first_vertex = 0);
    RenderPass &draw_indexed(usize index_count, usize first_index = 0);
    void        submit() const;
  };
}
