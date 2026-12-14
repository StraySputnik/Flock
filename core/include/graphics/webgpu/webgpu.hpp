#pragma once

#include "common.hpp"
#include "math/color.hpp"
#include "maybe.hpp"
#include "platform/window.hpp"

namespace Flock::Graphics::WebGPU {
  enum class PresentMode : u8 {
    FIFO      = 0x00000001,
    Immediate = 0x00000003,
    Mailbox   = 0x00000004,
  };

  enum class TextureFormat : u8 {
    None        = 0x00000000,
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

  bool          is_srgb(TextureFormat format);
  TextureFormat to_srgb(TextureFormat format);
  bool          is_depth(TextureFormat format);

  enum class TextureViewDimension : u8 {
    D1        = 0x00000001,
    D2        = 0x00000002,
    D2Array   = 0x00000003,
    Cube      = 0x00000004,
    CubeArray = 0x00000005,
    D3        = 0x00000006,
  };

  enum class SamplerType : u8 {
    Filtering    = 0x00000002,
    NonFiltering = 0x00000003,
    Comparison   = 0x00000004,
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
    Undefined    = 0x00000000,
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
    Float           = 0x00000002,
    UnfilteredFloat = 0x00000003,
    Depth           = 0x00000004,
    Sint            = 0x00000005,
    Uint            = 0x00000006,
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
    VertexLayout        &push(usize shader_location, VertexFormat format);
    usize                stride() const;
  };

  struct FLK_API UniformEntry {
    usize binding  = 0;
    usize size     = 64;
    bool  vertex   = false;
    bool  fragment = false;
  };

  struct FLK_API TextureEntry {
    usize                binding     = 0;
    TextureSampleType    sample_type = TextureSampleType::Float;
    TextureViewDimension dimension   = TextureViewDimension::D2;
    bool                 vertex      = false;
    bool                 fragment    = false;
  };

  struct FLK_API SamplerEntry {
    usize       binding  = 0;
    SamplerType type     = SamplerType::Filtering;
    bool        vertex   = false;
    bool        fragment = false;
  };

  struct FLK_API BindGroupLayout {
    Vec<UniformEntry> uniforms = {};
    Vec<TextureEntry> textures = {};
    Vec<SamplerEntry> samplers = {};

    BindGroupLayout &uniform(UniformEntry entry);
    BindGroupLayout &texture(TextureEntry entry);
    BindGroupLayout &sampler(SamplerEntry entry);

    bool has_uniform(usize slot) const;
    bool has_texture(usize slot) const;
    bool has_sampler(usize slot) const;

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
    void               *webgpu_surface_ = nullptr;
    SurfaceConfig       config_         = {};

  public:
    static Vec<TextureFormat> supported_color_formats(const Window &window);
    static Maybe<Surface>     make(const Window &window, SurfaceConfig config);

    Surface(const Surface &other) = delete;
    Surface(Surface &&other) noexcept;
    Surface &operator=(const Surface &other) = delete;
    Surface &operator=(Surface &&other) noexcept;
    ~Surface();

    void         *ptr() const;
    TextureFormat color_format() const;

    void configure(SurfaceConfig config);
    void present() const;

  private:
    Surface() = default;
  };

  struct FLK_API RenderPipelineConfig {
    String            wgsl_source       = {};
    String            vs_entry          = String("vs_main");
    String            fs_entry          = String("fs_main");
    bool              fragment          = true;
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
    TextureFormat     depth_format      = TextureFormat::Depth32F;
    u8                multisample_count = 1;
  };

  class FLK_API RenderPipeline {
    void *webgpu_pipeline_ = nullptr;

  public:
    static Maybe<RenderPipeline> compile(RenderPipelineConfig config);

    RenderPipeline(const RenderPipeline &other) = delete;
    RenderPipeline(RenderPipeline &&other) noexcept;
    RenderPipeline &operator=(const RenderPipeline &other) = delete;
    RenderPipeline &operator=(RenderPipeline &&other) noexcept;
    ~RenderPipeline();

    void *ptr() const;

  private:
    RenderPipeline() = default;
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
    void        *webgpu_buffer_ = nullptr;
    BufferConfig config_;

  public:
    static Maybe<Buffer> make(BufferConfig config);

    Buffer(const Buffer &other) = delete;
    Buffer(Buffer &&other) noexcept;
    Buffer &operator=(const Buffer &other) = delete;
    Buffer &operator=(Buffer &&other) noexcept;
    ~Buffer();

    void *ptr() const;
    usize size() const;

    bool is_writable() const;
    bool is_readable() const;
    bool is_vertex() const;
    bool is_index() const;
    bool is_uniform() const;
    void write(const void *data, usize size, usize offset = 0) const;

  private:
    Buffer() = default;
  };

  struct FLK_API TextureConfig {
    u32           width             = 0;
    u32           height            = 0;
    u32           layer_count       = 1;
    TextureFormat format            = TextureFormat::RGBA8UN;
    u8            multisample_count = 1;
    u8            mip_level_count   = 1;
    bool          binding           = false;
    bool          copy_dst          = false;
    bool          copy_src          = false;
    bool          render            = false;
  };

  struct FLK_API TextureWriteConfig {
    u32 pixel_count    = 0;
    u32 pixel_offset   = 0;
    u32 pixels_per_row = 0;
    u32 origin_x       = 0;
    u32 origin_y       = 0;
    u32 aspect_x       = 0;
    u32 aspect_y       = 0;
    u8  mip_level      = 0;
    u32 layer          = 0;
  };

  class FLK_API Texture {
    void         *webgpu_texture_ = nullptr;
    TextureConfig config_         = {};

  public:
    static Maybe<Texture> target(const Surface &surface);
    static Maybe<Texture> make(TextureConfig config);
    static Maybe<Texture> white(TextureConfig config);
    static Maybe<Texture> black(TextureConfig config);
    static Maybe<Texture> single_color(TextureConfig config, Color4u8 color);

    Texture(const Texture &other) = delete;
    Texture(Texture &&other) noexcept;
    Texture &operator=(const Texture &other) = delete;
    Texture &operator=(Texture &&other) noexcept;
    ~Texture();

    void *ptr() const;

    u32           width() const;
    u32           height() const;
    u32           layer_count() const;
    TextureFormat format() const;
    u8            format_size() const;
    u8            multisample_count() const;
    u8            mip_level_count() const;
    void          write(const void *pixel_data, TextureWriteConfig config) const;

  private:
    Texture() = default;
  };

  struct FLK_API TextureViewConfig {
    u32                  array_layer = 0;
    u32                  mip_level   = 0;
    TextureViewDimension dimension   = TextureViewDimension::D2;
    TextureFormat        format      = TextureFormat::None;
  };

  class FLK_API TextureView {
    void             *webgpu_view_ = nullptr;
    TextureViewConfig config_      = {};

  public:
    static Maybe<TextureView> make(const Texture &texture, TextureViewConfig config);

    TextureView(const TextureView &other) = delete;
    TextureView(TextureView &&other) noexcept;
    TextureView &operator=(const TextureView &other) = delete;
    TextureView &operator=(TextureView &&other) noexcept;
    ~TextureView();

    void *ptr() const;

  private:
    TextureView() = default;
  };

  struct FLK_API SamplerConfig {
    AddressMode address_mode_u  = AddressMode::ClampToEdge;
    AddressMode address_mode_v  = AddressMode::ClampToEdge;
    AddressMode address_mode_w  = AddressMode::ClampToEdge;
    FilterMode  mag_filter      = FilterMode::Linear;
    FilterMode  min_filter      = FilterMode::Linear;
    FilterMode  mipmap_filter   = FilterMode::Linear;
    u8          mip_level_count = 1;
    CompareFunc compare_func    = CompareFunc::Undefined;
  };

  class FLK_API Sampler {
    void *webgpu_sampler_ = nullptr;

  public:
    static Maybe<Sampler> make(SamplerConfig config);

    Sampler(const Sampler &other) = delete;
    Sampler(Sampler &&other) noexcept;
    Sampler &operator=(const Sampler &other) = delete;
    Sampler &operator=(Sampler &&other) noexcept;
    ~Sampler();

    void *ptr() const;

  private:
    Sampler() = default;
  };

  class FLK_API RenderView {
    TextureView *target_ = nullptr;
    TextureView *depth_  = nullptr;
    TextureView *msaa_   = nullptr;

  public:
    void set_color(TextureView &color);
    void set_depth(TextureView &depth);
    void set_msaa(TextureView &msaa);

    const TextureView *color() const;
    const TextureView *depth() const;
    const TextureView *msaa() const;
  };

  struct FLK_API BufferUniform {
    usize   binding = 0;
    Buffer *buffer  = nullptr;
    usize   offset  = 0;
    usize   size    = 0;
  };

  struct FLK_API TextureUniform {
    usize        binding = 0;
    TextureView *texture = nullptr;
  };

  struct FLK_API SamplerUniform {
    usize    binding = 0;
    Sampler *sampler = nullptr;
  };

  struct FLK_API BindGroup {
    BindGroupLayout     layout   = {};
    Vec<BufferUniform>  uniforms = {};
    Vec<TextureUniform> textures = {};
    Vec<SamplerUniform> samplers = {};

    static BindGroup begin(const BindGroupLayout &layout);
    BindGroup       &uniform(usize slot, Buffer &buffer, usize offset = 0, usize size = 0);
    BindGroup       &texture(usize slot, TextureView &texture);
    BindGroup       &sampler(usize slot, Sampler &sampler);

    void *into_webgpu() const;
  };

  struct FLK_API RenderPassConfig {
    bool        color_attach = true;
    bool        depth_attach = true;
    Color4u8    clear_color  = Color4u8::black();
    f32         clear_depth  = 1.0f;
    LoadConfig  load         = {};
    StoreConfig store        = {};
    bool        depth_write  = true;
  };

  class FLK_API RenderPass {
    void *webgpu_command_encoder_     = nullptr;
    void *webgpu_render_pass_encoder_ = nullptr;

  public:
    static Maybe<RenderPass> begin(const RenderView &view, RenderPassConfig config);

    RenderPass(const RenderPass &other) = delete;
    RenderPass(RenderPass &&other) noexcept;
    RenderPass &operator=(const RenderPass &other) = delete;
    RenderPass &operator=(RenderPass &&other) noexcept;
    ~RenderPass();

    RenderPass &set_pipeline(const RenderPipeline &pipeline);
    RenderPass &set_vertex_buffer(usize slot, const Buffer &buffer);
    RenderPass &set_index_buffer(const Buffer &buffer, IndexFormat format);
    RenderPass &set_bind_group(usize idx, const BindGroup &bind_group);
    RenderPass &draw(usize vertex_count, usize first_vertex = 0);
    RenderPass &draw_indexed(usize idx_count, usize first_idx = 0);
    void        submit() const;

  private:
    RenderPass() = default;
  };
} // namespace Flock::Graphics::WebGPU
