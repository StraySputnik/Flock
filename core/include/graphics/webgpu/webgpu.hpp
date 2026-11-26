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

  enum class TextureFormat : u8 {
    R8UN        = 0x00000001,
    R8SN        = 0x00000002,
    R8U         = 0x00000003,
    R8S         = 0x00000004,
    R16UN       = 0x00000005,
    R16SN       = 0x00000006,
    R16U        = 0x00000007,
    R16S        = 0x00000008,
    R16F        = 0x00000009,
    RG8UN       = 0x0000000A,
    RG8SN       = 0x0000000B,
    RG8U        = 0x0000000C,
    RG8S        = 0x0000000D,
    R32F        = 0x0000000E,
    R32U        = 0x0000000F,
    R32S        = 0x00000010,
    RG16UN      = 0x00000011,
    RG16SN      = 0x00000012,
    RG16U       = 0x00000013,
    RG16S       = 0x00000014,
    RG16F       = 0x00000015,
    RGBA8UN     = 0x00000016,
    RGBA8UNSrgb = 0x00000017,
    RGBA8SN     = 0x00000018,
    RGBA8U      = 0x00000019,
    RGBA8S      = 0x0000001A,
    BGRA8U      = 0x0000001B,
    BGRA8UNSrgb = 0x0000001C,
    RG32F       = 0x00000021,
    RG32U       = 0x00000022,
    RG32S       = 0x00000023,
    RGBA16UN    = 0x00000024,
    RGBA16SN    = 0x00000025,
    RGBA16U     = 0x00000026,
    RGBA16S     = 0x00000027,
    RGBA16F     = 0x00000028,
    RGBA32F     = 0x00000029,
    RGBA32U     = 0x0000002A,
    RGBA32S     = 0x0000002B,
    Depth16UN   = 0x0000002D,
    Depth24     = 0x0000002E,
    Depth32F    = 0x00000030,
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

  enum class BlendFactor : u8 {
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

  enum class CompareFunc : u8 {
    Never        = 0x00000001,
    Less         = 0x00000002,
    Equal        = 0x00000003,
    LessEqual    = 0x00000004,
    Greater      = 0x00000005,
    NotEqual     = 0x00000006,
    GreaterEqual = 0x00000007,
    Always       = 0x00000008,
  };

  enum class TextureSampleType : u8 {
    Float = 0x00000002,
    Depth = 0x00000004,
    Sint  = 0x00000005,
    Uint  = 0x00000006,
  };

  enum class AddressMode : u8 {
    ClampToEdge  = 0x00000001,
    Repeat       = 0x00000002,
    MirrorRepeat = 0x00000003,
  };

  enum class FilterMode : u8 {
    Nearest = 0x00000001,
    Linear  = 0x00000002,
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

    static VertexLayout begin();

    VertexLayout &push(usize shader_location, VertexFormat format);
    usize         stride() const;
  };

  struct FLK_API UniformEntry {
    usize binding  = 0;
    usize size     = 64;
    bool  vertex   = false;
    bool  fragment = false;
  };

  struct FLK_API Texture2DEntry {
    usize             binding     = 0;
    TextureSampleType sample_type = TextureSampleType::Float;
    bool              vertex      = false;
    bool              fragment    = false;
  };

  struct FLK_API SamplerEntry {
    usize binding  = 0;
    bool  vertex   = false;
    bool  fragment = false;
  };

  struct FLK_API BindGroupLayout {
    Vec<UniformEntry>   uniforms    = {};
    Vec<Texture2DEntry> textures_2d = {};
    Vec<SamplerEntry>   samplers    = {};

    static BindGroupLayout begin();

    BindGroupLayout &uniform(usize slot, usize size);
    BindGroupLayout &vs_uniform(usize slot, usize size);
    BindGroupLayout &fs_uniform(usize slot, usize size);

    BindGroupLayout &texture_2d(usize slot, TextureSampleType sample_type = TextureSampleType::Float);
    BindGroupLayout &vs_texture_2d(usize slot, TextureSampleType sample_type = TextureSampleType::Float);
    BindGroupLayout &fs_texture_2d(usize slot, TextureSampleType sample_type = TextureSampleType::Float);

    BindGroupLayout &sampler(usize slot);
    BindGroupLayout &vs_sampler(usize slot);
    BindGroupLayout &fs_sampler(usize slot);

    bool  has_uniform(usize slot) const;
    bool  has_texture_2d(usize slot) const;
    bool  has_sampler(usize slot) const;
    void *into_webgpu() const;
  };

  struct FLK_API SurfaceConfig {
    u16           width        = 0;
    u16           height       = 0;
    PresentMode   present_mode = PresentMode::FIFO;
    TextureFormat color_format = TextureFormat::RGBA8UNSrgb;
    AlphaMode     alpha_mode   = AlphaMode::Auto;
  };

  class FLK_API Surface {
    inline static usize surface_count_  = 0;
    void *              webgpu_surface_ = nullptr;
    SurfaceConfig       config_         = {};

  public:
    static Maybe<Surface> create(const Window &window, SurfaceConfig config);

    Surface()                     = default;
    Surface(const Surface &other) = delete;
    Surface(Surface &&other) noexcept;
    Surface &operator=(const Surface &other) = delete;
    Surface &operator=(Surface &&other) noexcept;
    ~Surface();

    void          release();
    bool          is_valid() const;
    void *        get_webgpu_ptr() const;
    TextureFormat get_color_format() const;

    void configure(SurfaceConfig config);
    void present() const;
  };

  struct FLK_API RenderPipelineConfig {
    String            wgsl_source       = "";
    String            vs_entry          = "vs_main";
    String            fs_entry          = "fs_main";
    VertexLayout      vertex_layout     = {};
    BindGroupLayout   bind_group0       = {};
    BindGroupLayout   bind_group1       = {};
    BindGroupLayout   bind_group2       = {};
    BindGroupLayout   bind_group3       = {};
    PrimitiveTopology topology          = PrimitiveTopology::TriangleList;
    FaceWinding       winding           = FaceWinding::CCW;
    CullMode          cull_mode         = CullMode::None;
    TextureFormat     color_format      = TextureFormat::RGBA8UNSrgb;
    BlendConfig       blend             = {};
    WriteMask         write_mask        = {};
    bool              depth_enabled     = true;
    bool              depth_write       = true;
    CompareFunc       depth_compare     = CompareFunc::LessEqual;
    TextureFormat     depth_format      = TextureFormat::Depth24;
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
    usize size() const;

    bool is_writable() const;
    bool is_readable() const;
    bool is_vertex() const;
    bool is_index() const;
    bool is_uniform() const;
    void write(const void *data, usize size, usize offset = 0) const;
  };

  struct FLK_API Texture2DConfig {
    u32           width             = 0;
    u32           height            = 0;
    TextureFormat format            = TextureFormat::RGBA8UN;
    u8            multisample_count = 1;
    u8            mip_level_count   = 1;
    bool          binding           = false;
    bool          copy_dst          = false;
    bool          copy_src          = false;
    bool          render            = false;
  };

  struct FLK_API Texture2DWriteConfig {
    u32 pixel_count    = 0;
    u32 pixel_offset   = 0;
    u32 pixels_per_row = 0;
    u32 origin_x       = 0;
    u32 origin_y       = 0;
    u32 aspect_x       = 0;
    u32 aspect_y       = 0;
    u8  mip_level      = 0;
  };

  class FLK_API Texture2D {
    void *          webgpu_texture_      = nullptr;
    void *          webgpu_texture_view_ = nullptr;
    Texture2DConfig config_              = {};

  public:
    static Maybe<Texture2D> get_target_texture(const Surface &surface);
    static Maybe<Texture2D> create(Texture2DConfig config);

    Texture2D()                       = default;
    Texture2D(const Texture2D &other) = delete;
    Texture2D(Texture2D &&other) noexcept;
    Texture2D &operator=(const Texture2D &other) = delete;
    Texture2D &operator=(Texture2D &&other) noexcept;
    ~Texture2D();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;
    void *get_webgpu_view_ptr() const;

    u32  width() const;
    u32  height() const;
    u8   format_size() const;
    u8   mip_level_count() const;
    void write(const void *data, Texture2DWriteConfig config) const;
  };

  struct FLK_API SamplerConfig {
    AddressMode address_mode_u  = AddressMode::ClampToEdge;
    AddressMode address_mode_v  = AddressMode::ClampToEdge;
    AddressMode address_mode_w  = AddressMode::ClampToEdge;
    FilterMode  mag_filter      = FilterMode::Linear;
    FilterMode  min_filter      = FilterMode::Linear;
    FilterMode  mipmap_filter   = FilterMode::Linear;
    u8          mip_level_count = 1;
  };

  class FLK_API Sampler {
    void *webgpu_sampler_ = nullptr;

  public:
    static Maybe<Sampler> create(SamplerConfig config);

    Sampler()                     = default;
    Sampler(const Sampler &other) = delete;
    Sampler(Sampler &&other) noexcept;
    Sampler &operator=(const Sampler &other) = delete;
    Sampler &operator=(Sampler &&other) noexcept;
    ~Sampler();

    void  release();
    bool  is_valid() const;
    void *get_webgpu_ptr() const;
  };

  struct FLK_API RenderViewConfig {
    bool          depth_enabled             = true;
    TextureFormat depth_format      = TextureFormat::Depth24;
    u8            multisample_count = 1;
  };

  class FLK_API RenderView {
    Texture2D target_ = {};
    Texture2D depth_  = {};
    Texture2D msaa_   = {};

  public:
    static Maybe<RenderView> from_surface(const Surface &surface, RenderViewConfig config);

    void release();
    bool is_valid() const;

    void *get_webgpu_target_ptr() const;
    void *get_webgpu_depth_ptr() const;
    void *get_webgpu_msaa_ptr() const;
  };

  struct FLK_API BufferUniform {
    usize   binding = 0;
    Buffer *buffer  = nullptr;
    usize   offset  = 0;
    usize   size    = 0;
  };

  struct FLK_API Texture2DUniform {
    usize      binding    = 0;
    Texture2D *texture_2d = nullptr;
  };

  struct FLK_API SamplerUniform {
    usize    binding = 0;
    Sampler *sampler = nullptr;
  };

  struct FLK_API BindGroup {
    BindGroupLayout       layout      = {};
    Vec<BufferUniform>    uniforms    = {};
    Vec<Texture2DUniform> textures_2d = {};
    Vec<SamplerUniform>   samplers    = {};

    static BindGroup begin(const BindGroupLayout &layout);
    BindGroup &      uniform(usize slot, Buffer &buffer, usize offset = 0, usize size = 0);
    BindGroup &      texture_2d(usize slot, Texture2D &texture_2d);
    BindGroup &      sampler(usize slot, Sampler &sampler);

    void *into_webgpu() const;
  };

  struct FLK_API RenderPassConfig {
    Color4u8    clear_color = Color4u8::black();
    f32         clear_depth = 1.0f;
    LoadConfig  load        = {};
    StoreConfig store       = {};
    bool        depth_write = true;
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
    RenderPass &set_bind_group(usize idx, const BindGroup &bind_group);
    RenderPass &draw(usize vertex_count, usize first_vertex = 0);
    RenderPass &draw_indexed(usize idx_count, usize first_idx = 0);
    void        submit() const;
  };
}
