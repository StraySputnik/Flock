#include "graphics/webgpu/webgpu.hpp"

#include <webgpu/webgpu.h>

#include "debug/print.hpp"

namespace Flock::Graphics::WebGPU {
  namespace {
    WGPUAdapter request_adapter_sync(WGPUInstance instance, const WGPURequestAdapterOptions *options) {
      if (!instance) {
        return nullptr;
      }

      struct State {
        WGPUAdapter adapter = nullptr;
        bool        done    = false;
      } state;

      WGPURequestAdapterCallbackInfo cb = {};
      cb.mode = WGPUCallbackMode_AllowSpontaneous;
      cb.userdata1 = &state;
      cb.callback = [](WGPURequestAdapterStatus status, WGPUAdapter adapter, WGPUStringView message, void *u1, void *) {
        auto *s = static_cast<State *>(u1);
        if (status == WGPURequestAdapterStatus_Success) {
          s->adapter = adapter;
        } else {
          Debug::eprintln("Adapter request failed: %.*s", (int) message.length, message.data);
        }

        s->done = true;
      };

      wgpuInstanceRequestAdapter(instance, options, cb);
      while (!state.done) {
        wgpuInstanceProcessEvents(instance);
      }

      return state.adapter;
    }

    WGPUDevice request_device_sync(WGPUInstance instance, WGPUAdapter adapter, const WGPUDeviceDescriptor *desc) {
      if (!instance || !adapter) {
        return nullptr;
      }

      struct State {
        WGPUDevice device = nullptr;
        bool       done   = false;
      } state;

      WGPURequestDeviceCallbackInfo cb = {};
      cb.mode = WGPUCallbackMode_AllowSpontaneous;
      cb.userdata1 = &state;
      cb.callback = [](WGPURequestDeviceStatus status, WGPUDevice device, WGPUStringView message, void *u1, void *) {
        auto *s = static_cast<State *>(u1);
        if (status == WGPURequestDeviceStatus_Success) {
          s->device = device;
        } else {
          Debug::eprintln("Device request failed: %.*s", (int) message.length, message.data);
        }

        s->done = true;
      };

      wgpuAdapterRequestDevice(adapter, desc, cb);
      while (!state.done) {
        wgpuInstanceProcessEvents(instance);
      }

      return state.device;
    }

    WGPUSurface create_surface(WGPUInstance instance, const NativeWindow &window) {
      if (!instance) {
        return nullptr;
      }

      WGPUSurfaceDescriptor desc = {};
      switch (window.system) {
        case WindowSystem::Win32: {
          WGPUSurfaceSourceWindowsHWND src{};
          src.chain.sType  = WGPUSType_SurfaceSourceWindowsHWND;
          src.hinstance    = window.hinstance;
          src.hwnd         = window.handle;
          desc.nextInChain = &src.chain;
          return wgpuInstanceCreateSurface(instance, &desc);
        }
        case WindowSystem::Metal: {
          WGPUSurfaceSourceMetalLayer src{};
          src.chain.sType  = WGPUSType_SurfaceSourceMetalLayer;
          src.layer        = window.handle;
          desc.nextInChain = &src.chain;
          return wgpuInstanceCreateSurface(instance, &desc);
        }
        case WindowSystem::Wayland: {
          WGPUSurfaceSourceWaylandSurface src{};
          src.chain.sType  = WGPUSType_SurfaceSourceWaylandSurface;
          src.display      = window.display;
          src.surface      = window.handle;
          desc.nextInChain = &src.chain;
          return wgpuInstanceCreateSurface(instance, &desc);
        }
        case WindowSystem::Xlib: {
          WGPUSurfaceSourceXlibWindow src{};
          src.chain.sType  = WGPUSType_SurfaceSourceXlibWindow;
          src.display      = window.display;
          src.window       = window.xlibWindow;
          desc.nextInChain = &src.chain;
          return wgpuInstanceCreateSurface(instance, &desc);
        }
      }

      return nullptr;
    }

    bool is_surface_color_format_supported(WGPUSurface surface, WGPUAdapter adapter, ColorFormat format) {
      WGPUSurfaceCapabilities caps{};
      wgpuSurfaceGetCapabilities(surface, adapter, &caps);

      bool supported = false;
      for (usize i = 0; i < caps.formatCount; i++) {
        if (caps.formats[i] == (WGPUTextureFormat) format) {
          supported = true;
          break;
        }
      }

      wgpuSurfaceCapabilitiesFreeMembers(caps);
      return supported;
    }

    void configure_surface(WGPUSurface surface, WGPUAdapter adapter, WGPUDevice device, SurfaceConfig config) {
      if (config.width == 0 || config.height == 0) {
        return;
      }

      ASSERT(is_surface_color_format_supported(surface, adapter, config.color_format), "Color format not supported");
      WGPUSurfaceConfiguration cfg{};
      cfg.device      = device;
      cfg.format      = (WGPUTextureFormat) config.color_format;
      cfg.usage       = WGPUTextureUsage_RenderAttachment;
      cfg.width       = (u32) config.width;
      cfg.height      = (u32) config.height;
      cfg.presentMode = (WGPUPresentMode) config.present_mode;
      cfg.alphaMode   = (WGPUCompositeAlphaMode) config.alpha_mode;
      wgpuSurfaceConfigure(surface, &cfg);
    }

    usize attr_size(WGPUVertexFormat format) {
      switch (format) {
        case WGPUVertexFormat_Uint8:
        case WGPUVertexFormat_Sint8:
          return 1;
        case WGPUVertexFormat_Uint16:
        case WGPUVertexFormat_Sint16:
        case WGPUVertexFormat_Float16:
        case WGPUVertexFormat_Uint8x2:
        case WGPUVertexFormat_Sint8x2:
          return 2;
        case WGPUVertexFormat_Uint32:
        case WGPUVertexFormat_Sint32:
        case WGPUVertexFormat_Float32:
        case WGPUVertexFormat_Uint16x2:
        case WGPUVertexFormat_Sint16x2:
        case WGPUVertexFormat_Float16x2:
        case WGPUVertexFormat_Uint8x4:
        case WGPUVertexFormat_Sint8x4:
          return 4;
        case WGPUVertexFormat_Uint32x2:
        case WGPUVertexFormat_Sint32x2:
        case WGPUVertexFormat_Float32x2:
        case WGPUVertexFormat_Uint16x4:
        case WGPUVertexFormat_Sint16x4:
        case WGPUVertexFormat_Float16x4:
          return 8;
        case WGPUVertexFormat_Uint32x3:
        case WGPUVertexFormat_Sint32x3:
        case WGPUVertexFormat_Float32x3:
          return 12;
        case WGPUVertexFormat_Uint32x4:
        case WGPUVertexFormat_Sint32x4:
        case WGPUVertexFormat_Float32x4:
          return 16;
        default:
          return 0;
      }
    }
  }

  static WGPUInstance webgpu_instance = {};
  static WGPUAdapter  webgpu_adapter  = {};
  static WGPUDevice   webgpu_device   = {};
  static WGPUQueue    webgpu_queue    = {};

  static bool is_webgpu_initialized() {
    return webgpu_instance && webgpu_adapter && webgpu_device && webgpu_queue;
  }

  static bool start_webgpu(const Window &window) {
    if (is_webgpu_initialized()) {
      return true;
    }

    WGPUInstanceDescriptor instance_desc = {};
    WGPUInstance           instance      = wgpuCreateInstance(&instance_desc);
    if (!instance) {
      return false;
    }

    WGPUSurface surface = create_surface(instance, window.native_window());
    if (!surface) {
      wgpuInstanceRelease(instance);
      return false;
    }

    WGPURequestAdapterOptions adapter_opts = {
      .powerPreference   = WGPUPowerPreference_HighPerformance,
      .compatibleSurface = surface,
    };

    WGPUAdapter adapter = request_adapter_sync(instance, &adapter_opts);
    if (!adapter) {
      wgpuSurfaceRelease(surface);
      wgpuInstanceRelease(instance);
      return false;
    }

    WGPUDeviceDescriptor device_desc                 = {};
    device_desc.uncapturedErrorCallbackInfo.callback =
        [](WGPUDevice const *, WGPUErrorType type, WGPUStringView msg, void *, void *) {
          Debug::eprintln("WebGPU Error 0x%08X: %.*s", (int) type, msg.length, msg.data);
        };

    WGPUDevice device = request_device_sync(instance, adapter, &device_desc);
    if (!device) {
      wgpuAdapterRelease(adapter);
      wgpuSurfaceRelease(surface);
      wgpuInstanceRelease(instance);
      return false;
    }

    WGPUQueue queue = wgpuDeviceGetQueue(device);
    if (!queue) {
      wgpuDeviceRelease(device);
      wgpuAdapterRelease(adapter);
      wgpuSurfaceRelease(surface);
      wgpuInstanceRelease(instance);
      return false;
    }

    wgpuSurfaceRelease(surface);
    webgpu_instance = instance;
    webgpu_adapter  = adapter;
    webgpu_device   = device;
    webgpu_queue    = queue;
    return true;
  }

  static void stop_webgpu() {
    if (!is_webgpu_initialized()) {
      return;
    }

    wgpuQueueRelease(webgpu_queue);
    wgpuDeviceRelease(webgpu_device);
    wgpuAdapterRelease(webgpu_adapter);
    wgpuInstanceRelease(webgpu_instance);
  }

  VertexLayout &VertexLayout::push(usize shader_location, VertexFormat format) {
    VertexAttribute attr{
      .offset          = stride(),
      .shader_location = shader_location,
      .format          = format,
    };

    attributes.push(attr);
    return *this;
  }

  usize VertexLayout::stride() const {
    usize max_offset     = 0;
    usize last_attr_size = 0;

    for (auto attr: attributes) {
      if (attr.offset < max_offset) {
        continue;
      }

      max_offset     = attr.offset;
      last_attr_size = attr_size((WGPUVertexFormat) attr.format);
    }

    return max_offset + last_attr_size;
  }

  Maybe<Surface> Surface::create(const Window &window, SurfaceConfig config) {
    if (surface_count_ == 0) {
      if (!start_webgpu(window)) {
        return {};
      }
    }

    WGPUSurface wgpu_surface = create_surface(webgpu_instance, window.native_window());
    if (!wgpu_surface) {
      if (surface_count_ == 0) {
        stop_webgpu();
      }

      return {};
    }

    surface_count_++;
    Surface surface         = {};
    surface.webgpu_surface_ = wgpu_surface;
    surface.configure(config);
    return surface;
  }

  Surface::Surface(Surface &&other) noexcept {
    webgpu_surface_       = other.webgpu_surface_;
    other.webgpu_surface_ = nullptr;
  }

  Surface &Surface::operator=(Surface &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    webgpu_surface_       = other.webgpu_surface_;
    other.webgpu_surface_ = nullptr;

    return *this;
  }

  Surface::~Surface() {
    release();
  }

  void Surface::release() {
    if (!webgpu_surface_) {
      return;
    }

    surface_count_--;
    wgpuSurfaceUnconfigure((WGPUSurface) webgpu_surface_);
    wgpuSurfaceRelease((WGPUSurface) webgpu_surface_);
    if (surface_count_ == 0) {
      stop_webgpu();
    }

    webgpu_surface_ = nullptr;
  }

  bool Surface::is_valid() const {
    return webgpu_surface_ != nullptr;
  }

  void *Surface::get_webgpu_ptr() const {
    return webgpu_surface_;
  }

  void Surface::configure(SurfaceConfig config) const {
    if (!is_valid()) {
      return;
    }

    configure_surface((WGPUSurface) webgpu_surface_, webgpu_adapter, webgpu_device, config);
  }

  void Surface::present() const {
    wgpuSurfacePresent((WGPUSurface) webgpu_surface_);
  }

  Maybe<RenderPipeline> RenderPipeline::compile(RenderPipelineConfig config) {
    if (!is_webgpu_initialized()) {
      return {};
    }

    WGPUShaderSourceWGSL shader_code{};
    shader_code.chain.sType = WGPUSType_ShaderSourceWGSL;
    shader_code.chain.next  = nullptr;
    shader_code.code        = {.data = config.wgsl_source.ptr(), .length = config.wgsl_source.size()};

    WGPUShaderModuleDescriptor shader_desc{};
    shader_desc.nextInChain        = &shader_code.chain;
    WGPUShaderModule shader_module = wgpuDeviceCreateShaderModule(webgpu_device, &shader_desc);
    if (!shader_module) {
      return {};
    }

    WGPUBlendState blend_state{};
    blend_state.color.srcFactor = (WGPUBlendFactor) config.blend.color.src;
    blend_state.color.dstFactor = (WGPUBlendFactor) config.blend.color.dst;
    blend_state.color.operation = (WGPUBlendOperation) config.blend.color.op;
    blend_state.alpha.srcFactor = (WGPUBlendFactor) config.blend.alpha.src;
    blend_state.alpha.dstFactor = (WGPUBlendFactor) config.blend.alpha.dst;
    blend_state.alpha.operation = (WGPUBlendOperation) config.blend.alpha.op;

    WGPUColorTargetState color_target_state{};
    color_target_state.format    = (WGPUTextureFormat) config.color_format;
    color_target_state.blend     = &blend_state;
    color_target_state.writeMask =
        (config.write_mask.r * WGPUColorWriteMask_Red) |
        (config.write_mask.g * WGPUColorWriteMask_Green) |
        (config.write_mask.b * WGPUColorWriteMask_Blue) |
        (config.write_mask.a * WGPUColorWriteMask_Alpha);

    WGPUVertexBufferLayout   vertex_layout{};
    Vec<WGPUVertexAttribute> attributes{};
    for (auto [offset, shader_location, format]: config.vertex_layout.attributes) {
      WGPUVertexAttribute attribute{};
      attribute.shaderLocation = shader_location;
      attribute.offset         = offset;
      attribute.format         = (WGPUVertexFormat) format;
      attributes.push(attribute);
    }

    vertex_layout.attributes     = attributes.ptr();
    vertex_layout.attributeCount = attributes.len();
    vertex_layout.arrayStride    = config.vertex_layout.stride();
    vertex_layout.stepMode       = WGPUVertexStepMode_Vertex;

    WGPUVertexState vertex_state{};
    vertex_state.module            = shader_module;
    vertex_state.entryPoint.data   = config.vs_entry.c_str();
    vertex_state.entryPoint.length = config.vs_entry.len();
    vertex_state.constantCount     = 0;
    vertex_state.constants         = nullptr;
    vertex_state.bufferCount       = 1;
    vertex_state.buffers           = &vertex_layout;

    WGPUPrimitiveState primitive_state{};
    primitive_state.topology         = (WGPUPrimitiveTopology) config.topology;
    primitive_state.stripIndexFormat = WGPUIndexFormat_Undefined;
    primitive_state.frontFace        = (WGPUFrontFace) config.winding;
    primitive_state.cullMode         = (WGPUCullMode) config.cull_mode;

    WGPUFragmentState fragment_state{};
    fragment_state.module            = shader_module;
    fragment_state.entryPoint.data   = config.fs_entry.c_str();
    fragment_state.entryPoint.length = config.fs_entry.len();
    fragment_state.constantCount     = 0;
    fragment_state.constants         = nullptr;
    fragment_state.targetCount       = 1;
    fragment_state.targets           = &color_target_state;

    // TODO: config.multisample_count
    WGPUMultisampleState multisample_state{};
    multisample_state.count                  = 1;
    multisample_state.mask                   = ~0u;
    multisample_state.alphaToCoverageEnabled = false;

    Vec<WGPUBindGroupLayoutEntry> bind_group_entries{};
    // TODO: fill group group entries

    WGPUBindGroupLayoutDescriptor bind_group_layout_desc{};
    bind_group_layout_desc.entryCount     = bind_group_entries.len();
    bind_group_layout_desc.entries        = bind_group_entries.ptr();
    WGPUBindGroupLayout bind_group_layout = wgpuDeviceCreateBindGroupLayout(webgpu_device, &bind_group_layout_desc);

    WGPUPipelineLayoutDescriptor layout_desc{};
    layout_desc.bindGroupLayoutCount = 1;
    layout_desc.bindGroupLayouts     = &bind_group_layout;
    WGPUPipelineLayout layout        = wgpuDeviceCreatePipelineLayout(webgpu_device, &layout_desc);

    WGPURenderPipelineDescriptor render_pipeline_desc{};
    render_pipeline_desc.vertex       = vertex_state;
    render_pipeline_desc.primitive    = primitive_state;
    render_pipeline_desc.fragment     = &fragment_state;
    render_pipeline_desc.depthStencil = nullptr;
    render_pipeline_desc.multisample  = multisample_state;
    render_pipeline_desc.layout       = layout;

    WGPURenderPipeline pipeline = wgpuDeviceCreateRenderPipeline(webgpu_device, &render_pipeline_desc);

    wgpuShaderModuleRelease(shader_module);
    wgpuBindGroupLayoutRelease(bind_group_layout);

    if (!pipeline) {
      return {};
    }

    RenderPipeline render_pipeline{};
    render_pipeline.webgpu_pipeline_ = pipeline;
    return render_pipeline;
  }

  RenderPipeline::RenderPipeline(RenderPipeline &&other) noexcept {
    webgpu_pipeline_       = other.webgpu_pipeline_;
    other.webgpu_pipeline_ = nullptr;
  }

  RenderPipeline &RenderPipeline::operator=(RenderPipeline &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    webgpu_pipeline_       = other.webgpu_pipeline_;
    other.webgpu_pipeline_ = nullptr;

    return *this;
  }

  RenderPipeline::~RenderPipeline() {
    release();
  }

  void RenderPipeline::release() {
    if (!webgpu_pipeline_) {
      return;
    }

    wgpuRenderPipelineRelease((WGPURenderPipeline) webgpu_pipeline_);
    webgpu_pipeline_ = nullptr;
  }

  bool RenderPipeline::is_valid() const {
    return webgpu_pipeline_ != nullptr;
  }

  void *RenderPipeline::get_webgpu_ptr() const {
    return webgpu_pipeline_;
  }

  Maybe<Buffer> Buffer::create(BufferConfig config) {
    if (!is_webgpu_initialized()) {
      return {};
    }

    WGPUBufferDescriptor desc{};
    desc.size             = config.size;
    desc.mappedAtCreation = false;
    desc.usage            =
        config.copy_dst * WGPUBufferUsage_CopyDst |
        config.copy_src * WGPUBufferUsage_CopySrc |
        config.vertex * WGPUBufferUsage_Vertex |
        config.index * WGPUBufferUsage_Index |
        config.uniform * WGPUBufferUsage_Uniform;
    WGPUBuffer buf = wgpuDeviceCreateBuffer(webgpu_device, &desc);
    if (!buf) {
      return {};
    }

    Buffer buffer{};
    buffer.webgpu_buffer_ = buf;
    buffer.config_        = config;
    return buffer;
  }

  Buffer::Buffer(Buffer &&other) noexcept {
    webgpu_buffer_       = other.webgpu_buffer_;
    config_              = other.config_;
    other.webgpu_buffer_ = nullptr;
    other.config_        = {};
  }

  Buffer &Buffer::operator=(Buffer &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    webgpu_buffer_       = other.webgpu_buffer_;
    config_              = other.config_;
    other.webgpu_buffer_ = nullptr;
    other.config_        = {};

    return *this;
  }

  Buffer::~Buffer() {
    release();
  }

  void Buffer::release() {
    if (webgpu_buffer_) {
      wgpuBufferRelease((WGPUBuffer) webgpu_buffer_);
    }

    webgpu_buffer_ = nullptr;
    config_        = {};
  }

  bool Buffer::is_valid() const {
    return webgpu_buffer_ != nullptr;
  }

  void *Buffer::get_webgpu_ptr() const {
    return webgpu_buffer_;
  }

  bool Buffer::is_writable() const {
    return config_.copy_dst;
  }

  bool Buffer::is_readable() const {
    return config_.copy_src;
  }

  bool Buffer::is_vertex() const {
    return config_.vertex;
  }

  bool Buffer::is_index() const {
    return config_.index;
  }

  bool Buffer::is_uniform() const {
    return config_.uniform;
  }

  void Buffer::write(const void *data, usize size, usize offset) const {
    if (!is_valid()) {
      return;
    }

    wgpuQueueWriteBuffer(webgpu_queue, (WGPUBuffer) webgpu_buffer_, offset, data, size);
  }

  Maybe<RenderView> RenderView::from_surface(const Surface &surface) {
    if (!is_webgpu_initialized()) {
      return {};
    }

    WGPUSurfaceTexture result{};
    wgpuSurfaceGetCurrentTexture((WGPUSurface) surface.get_webgpu_ptr(), &result);
    if (result.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal) {
      return {};
    }

    WGPUTexture               target = result.texture;
    WGPUTextureViewDescriptor target_view_desc{};
    target_view_desc.format          = wgpuTextureGetFormat(target);
    target_view_desc.arrayLayerCount = 1;
    target_view_desc.baseArrayLayer  = 0;
    target_view_desc.mipLevelCount   = 1;
    target_view_desc.baseMipLevel    = 0;
    target_view_desc.aspect          = WGPUTextureAspect_All;
    target_view_desc.dimension       = WGPUTextureViewDimension_2D;
    target_view_desc.usage           = WGPUTextureUsage_RenderAttachment;

    WGPUTextureView target_view = wgpuTextureCreateView(target, &target_view_desc);
    if (!target_view) {
      wgpuTextureRelease(target);
      return {};
    }

    RenderView view{};
    view.webgpu_texture_ = target;
    view.webgpu_view_    = target_view;
    return view;
  }

  RenderView::RenderView(RenderView &&other) noexcept {
    webgpu_texture_       = other.webgpu_texture_;
    webgpu_view_          = other.webgpu_view_;
    other.webgpu_texture_ = nullptr;
    other.webgpu_view_    = nullptr;
  }

  RenderView &RenderView::operator=(RenderView &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    webgpu_texture_       = other.webgpu_texture_;
    webgpu_view_          = other.webgpu_view_;
    other.webgpu_texture_ = nullptr;
    other.webgpu_view_    = nullptr;

    return *this;
  }

  RenderView::~RenderView() {
    release();
  }

  void RenderView::release() {
    if (webgpu_view_) {
      wgpuTextureViewRelease((WGPUTextureView) webgpu_view_);
    }
    if (webgpu_texture_) {
      wgpuTextureRelease((WGPUTexture) webgpu_texture_);
    }

    webgpu_texture_ = nullptr;
    webgpu_view_    = nullptr;
  }

  bool RenderView::is_valid() const {
    return webgpu_texture_ != nullptr && webgpu_texture_ != nullptr;
  }

  void *RenderView::get_webgpu_ptr() const {
    return webgpu_view_;
  }

  Maybe<RenderPass> RenderPass::begin(const RenderView &view, RenderPassConfig config) {
    if (!is_webgpu_initialized()) {
      return {};
    }

    WGPUCommandEncoderDescriptor command_encoder_desc{};
    WGPUCommandEncoder           command_encoder = wgpuDeviceCreateCommandEncoder(webgpu_device, &command_encoder_desc);
    if (!command_encoder) {
      return {};
    }

    auto [r, g, b, a] = config.clear_color.normalized();

    WGPURenderPassColorAttachment color_attachment{};
    color_attachment.clearValue    = WGPUColor{.r = r, .g = g, .b = b, .a = a};
    color_attachment.loadOp        = config.load.color_attach ? WGPULoadOp_Clear : WGPULoadOp_Load;
    color_attachment.storeOp       = config.store.color_attach ? WGPUStoreOp_Store : WGPUStoreOp_Discard;
    color_attachment.view          = (WGPUTextureView) view.get_webgpu_ptr();
    color_attachment.resolveTarget = nullptr;
    color_attachment.depthSlice    = WGPU_DEPTH_SLICE_UNDEFINED;

    WGPURenderPassDescriptor render_pass_desc{};
    render_pass_desc.colorAttachmentCount     = 1;
    render_pass_desc.colorAttachments         = &color_attachment;
    render_pass_desc.depthStencilAttachment   = nullptr;
    WGPURenderPassEncoder render_pass_encoder = wgpuCommandEncoderBeginRenderPass(command_encoder, &render_pass_desc);
    if (!render_pass_encoder) {
      wgpuCommandEncoderRelease(command_encoder);
      return {};
    }

    RenderPass pass{};
    pass.webgpu_command_encoder_     = command_encoder;
    pass.webgpu_render_pass_encoder_ = render_pass_encoder;
    return pass;
  }

  RenderPass::RenderPass(RenderPass &&other) noexcept {
    webgpu_command_encoder_           = other.webgpu_command_encoder_;
    webgpu_render_pass_encoder_       = other.webgpu_render_pass_encoder_;
    other.webgpu_command_encoder_     = nullptr;
    other.webgpu_render_pass_encoder_ = nullptr;
  }

  RenderPass &RenderPass::operator=(RenderPass &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    release();

    webgpu_command_encoder_           = other.webgpu_command_encoder_;
    webgpu_render_pass_encoder_       = other.webgpu_render_pass_encoder_;
    other.webgpu_command_encoder_     = nullptr;
    other.webgpu_render_pass_encoder_ = nullptr;

    return *this;
  }

  RenderPass::~RenderPass() {
    release();
  }

  void RenderPass::release() {
    if (webgpu_render_pass_encoder_) {
      wgpuRenderPassEncoderRelease((WGPURenderPassEncoder) webgpu_render_pass_encoder_);
    }
    if (webgpu_command_encoder_) {
      wgpuCommandEncoderRelease((WGPUCommandEncoder) webgpu_command_encoder_);
    }

    webgpu_command_encoder_     = nullptr;
    webgpu_render_pass_encoder_ = nullptr;
  }

  bool RenderPass::is_valid() const {
    return webgpu_command_encoder_ != nullptr && webgpu_render_pass_encoder_ != nullptr;
  }

  RenderPass &RenderPass::set_pipeline(const RenderPipeline &pipeline) {
    if (!is_valid() || !pipeline.is_valid()) {
      return *this;
    }

    wgpuRenderPassEncoderSetPipeline(
      (WGPURenderPassEncoder) webgpu_render_pass_encoder_,
      (WGPURenderPipeline) pipeline.get_webgpu_ptr()
    );

    return *this;
  }

  RenderPass &RenderPass::set_vertex_buffer(usize slot, const Buffer &buffer) {
    if (!is_valid() || !buffer.is_valid() || !buffer.is_vertex()) {
      return *this;
    }

    wgpuRenderPassEncoderSetVertexBuffer(
      (WGPURenderPassEncoder) webgpu_render_pass_encoder_,
      slot,
      (WGPUBuffer) buffer.get_webgpu_ptr(),
      0,
      wgpuBufferGetSize((WGPUBuffer) buffer.get_webgpu_ptr())
    );

    return *this;
  }

  RenderPass &RenderPass::set_index_buffer(const Buffer &buffer, IndexFormat format) {
    if (!is_valid() || !buffer.is_valid() || !buffer.is_index()) {
      return *this;
    }

    wgpuRenderPassEncoderSetIndexBuffer(
      (WGPURenderPassEncoder) webgpu_render_pass_encoder_,
      (WGPUBuffer) buffer.get_webgpu_ptr(),
      (WGPUIndexFormat) format,
      0,
      wgpuBufferGetSize((WGPUBuffer) buffer.get_webgpu_ptr())
    );

    return *this;
  }

  RenderPass &RenderPass::draw_indexed(usize index_count, usize first_index) {
    wgpuRenderPassEncoderDrawIndexed(
      (WGPURenderPassEncoder) webgpu_render_pass_encoder_,
      index_count,
      1,
      first_index,
      0,
      0
    );

    return *this;
  }

  RenderPass &RenderPass::draw(usize vertex_count, usize first_vertex) {
    wgpuRenderPassEncoderDraw(
      (WGPURenderPassEncoder) webgpu_render_pass_encoder_,
      vertex_count,
      1,
      first_vertex,
      0
    );

    return *this;
  }

  void RenderPass::submit() const {
    if (!is_webgpu_initialized()) {
      return;
    }

    wgpuRenderPassEncoderEnd((WGPURenderPassEncoder) webgpu_render_pass_encoder_);
    WGPUCommandBufferDescriptor desc{};
    WGPUCommandBuffer           cmd_buf = wgpuCommandEncoderFinish((WGPUCommandEncoder) webgpu_command_encoder_, &desc);
    if (!cmd_buf) {
      return;
    }

    wgpuQueueSubmit(webgpu_queue, 1, &cmd_buf);
  }
}
