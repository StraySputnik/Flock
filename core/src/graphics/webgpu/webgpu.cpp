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
      cb.mode                           = WGPUCallbackMode_AllowSpontaneous;
      cb.userdata1                      = &state;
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
      cb.mode                          = WGPUCallbackMode_AllowSpontaneous;
      cb.userdata1                     = &state;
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

    [[maybe_unused]] bool is_surface_color_format_supported(WGPUSurface surface, WGPUAdapter adapter,
                                                            TextureFormat format) {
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

    constexpr u8 format_size(TextureFormat format) {
      switch (format) {
        case TextureFormat::R8U:
        case TextureFormat::R8S:
        case TextureFormat::R8UN:
        case TextureFormat::R8SN:
          return 1;
        case TextureFormat::R16U:
        case TextureFormat::R16S:
        case TextureFormat::R16UN:
        case TextureFormat::R16SN:
        case TextureFormat::R16F:
        case TextureFormat::RG8U:
        case TextureFormat::RG8S:
        case TextureFormat::RG8UN:
        case TextureFormat::RG8SN:
        case TextureFormat::Depth16UN:
          return 2;
        case TextureFormat::R32U:
        case TextureFormat::R32S:
        case TextureFormat::R32F:
        case TextureFormat::RG16U:
        case TextureFormat::RG16S:
        case TextureFormat::RG16UN:
        case TextureFormat::RG16SN:
        case TextureFormat::RG16F:
        case TextureFormat::RGBA8U:
        case TextureFormat::RGBA8S:
        case TextureFormat::RGBA8UN:
        case TextureFormat::RGBA8SN:
        case TextureFormat::RGBA8UNSrgb:
        case TextureFormat::BGRA8U:
        case TextureFormat::BGRA8UNSrgb:
        case TextureFormat::Depth24:
        case TextureFormat::Depth32F:
          return 4;
        case TextureFormat::RG32U:
        case TextureFormat::RG32S:
        case TextureFormat::RG32F:
        case TextureFormat::RGBA16U:
        case TextureFormat::RGBA16S:
        case TextureFormat::RGBA16UN:
        case TextureFormat::RGBA16SN:
        case TextureFormat::RGBA16F:
          return 8;
        case TextureFormat::RGBA32U:
        case TextureFormat::RGBA32S:
        case TextureFormat::RGBA32F:
          return 16;
        default:
          return 0;
      }
    }

    void configure_surface(WGPUSurface surface, WGPUAdapter adapter, WGPUDevice device, SurfaceConfig config) {
      if (config.width == 0 || config.height == 0) {
        return;
      }

      ASSERT(is_surface_color_format_supported(surface, adapter, config.color_format), "Color format not supported");
      WGPUSurfaceConfiguration cfg{};
      cfg.device                 = device;
      cfg.format                 = (WGPUTextureFormat) config.color_format;
      cfg.usage                  = WGPUTextureUsage_RenderAttachment;
      cfg.width                  = (u32) config.width;
      cfg.height                 = (u32) config.height;
      cfg.presentMode            = (WGPUPresentMode) config.present_mode;
      cfg.alphaMode              = (WGPUCompositeAlphaMode) config.alpha_mode;
      WGPUTextureFormat view_fmt = WGPUTextureFormat_Undefined;
      if (!is_srgb(config.color_format)) {
        view_fmt            = (WGPUTextureFormat) (to_srgb(config.color_format));
        cfg.viewFormats     = &view_fmt;
        cfg.viewFormatCount = 1;
      }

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
  } // namespace

  static WGPUInstance webgpu_instance = {};
  static WGPUAdapter  webgpu_adapter  = {};
  static WGPUDevice   webgpu_device   = {};
  static WGPUQueue    webgpu_queue    = {};

  static bool is_webgpu_initialized() { return webgpu_instance && webgpu_adapter && webgpu_device && webgpu_queue; }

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

    static bool printed = false;
    if (!printed) {
      WGPUAdapterInfo info{};
      wgpuAdapterGetInfo(adapter, &info);
      Debug::println("[WebGPU] Device: %.*s", info.device.length, info.device.data);
      Debug::print("%s", "[WebGPU] Backend: ");
      switch (info.backendType) {
        case WGPUBackendType_WebGPU:
          Debug::println("%s", "WebGPU");
          break;
        case WGPUBackendType_D3D11:
          Debug::println("%s", "D3D11");
          break;
        case WGPUBackendType_D3D12:
          Debug::println("%s", "D3D12");
          break;
        case WGPUBackendType_Metal:
          Debug::println("%s", "Metal");
          break;
        case WGPUBackendType_Vulkan:
          Debug::println("%s", "Vulkan");
          break;
        case WGPUBackendType_OpenGL:
          Debug::println("%s", "OpenGL");
          break;
        case WGPUBackendType_OpenGLES:
          Debug::println("%s", "OpenGLES");
          break;
        default:
          Debug::println("%s", "Unknown");
          break;
      }

      printed = true;
    }

    WGPUDeviceDescriptor device_desc                 = {};
    device_desc.uncapturedErrorCallbackInfo.callback = [](WGPUDevice const *, WGPUErrorType type, WGPUStringView msg,
                                                          void *, void *) {
      Debug::eprintln("[WebGPU Error]\n%.*s", (int) msg.length, msg.data);
      PANIC();
    };

    device_desc.deviceLostCallbackInfo.mode     = WGPUCallbackMode_AllowSpontaneous;
    device_desc.deviceLostCallbackInfo.callback = [](WGPUDevice const *device, WGPUDeviceLostReason reason,
                                                     WGPUStringView msg, void *, void *) {
      if (reason == WGPUDeviceLostReason_FailedCreation) {
        Debug::eprintln("Failed to create WebGPU device:\n%.*s", (int) msg.length, msg.data);
        PANIC();
      }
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

    webgpu_queue    = nullptr;
    webgpu_device   = nullptr;
    webgpu_adapter  = nullptr;
    webgpu_instance = nullptr;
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

  bool is_srgb(TextureFormat format) {
    return format == TextureFormat::RGBA8UNSrgb || format == TextureFormat::BGRA8UNSrgb;
  }

  TextureFormat to_srgb(TextureFormat format) {
    switch (format) {
      case TextureFormat::RGBA8S:
      case TextureFormat::RGBA8SN:
      case TextureFormat::RGBA16U:
      case TextureFormat::RGBA8UN:
        return TextureFormat::RGBA8UNSrgb;
      case TextureFormat::BGRA8U:
        return TextureFormat::BGRA8UNSrgb;
      default:
        return TextureFormat::None;
    }
  }

  bool is_depth(TextureFormat format) {
    return format == TextureFormat::Depth16UN || format == TextureFormat::Depth24 || format == TextureFormat::Depth32F;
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

  BindGroupLayout &BindGroupLayout::uniform(UniformEntry entry) {
    uniforms.push(entry);
    return *this;
  }

  BindGroupLayout &BindGroupLayout::texture(TextureEntry entry) {
    textures.push(entry);
    return *this;
  }

  BindGroupLayout &BindGroupLayout::sampler(SamplerEntry entry) {
    samplers.push(entry);
    return *this;
  }

  bool BindGroupLayout::has_uniform(usize slot) const {
    for (auto u: uniforms) {
      if (u.binding == slot) {
        return true;
      }
    }

    return false;
  }

  bool BindGroupLayout::has_texture(usize slot) const {
    for (auto t: textures) {
      if (t.binding == slot) {
        return true;
      }
    }

    return false;
  }

  bool BindGroupLayout::has_sampler(usize slot) const {
    for (auto s: samplers) {
      if (s.binding == slot) {
        return true;
      }
    }

    return false;
  }

  void *BindGroupLayout::into_webgpu() const {
    ASSERT(is_webgpu_initialized(), "WebGPU not initialized");
    Vec<WGPUBindGroupLayoutEntry> bind_group_entries{};
    for (auto [binding, size, vertex, fragment]: uniforms) {
      WGPUBindGroupLayoutEntry entry{};
      entry.binding               = binding;
      entry.visibility            = WGPUShaderStage_Vertex * vertex | WGPUShaderStage_Fragment * fragment;
      entry.buffer.minBindingSize = size;
      entry.buffer.type           = WGPUBufferBindingType_Uniform;
      bind_group_entries.push(entry);
    }

    for (auto [binding, sample_type, dimension, vertex, fragment]: textures) {
      WGPUBindGroupLayoutEntry entry{};
      entry.binding               = binding;
      entry.visibility            = WGPUShaderStage_Vertex * vertex | WGPUShaderStage_Fragment * fragment;
      entry.texture.sampleType    = (WGPUTextureSampleType) sample_type;
      entry.texture.viewDimension = (WGPUTextureViewDimension) dimension;
      entry.texture.multisampled  = WGPU_FALSE;
      bind_group_entries.push(entry);
    }

    for (auto [binding, type, vertex, fragment]: samplers) {
      WGPUBindGroupLayoutEntry entry{};
      entry.binding      = binding;
      entry.visibility   = WGPUShaderStage_Vertex * vertex | WGPUShaderStage_Fragment * fragment;
      entry.sampler.type = (WGPUSamplerBindingType) type;
      bind_group_entries.push(entry);
    }

    WGPUBindGroupLayoutDescriptor bind_group_layout_desc{};
    bind_group_layout_desc.entryCount = bind_group_entries.len();
    bind_group_layout_desc.entries    = bind_group_entries.ptr();
    WGPUBindGroupLayout layout        = wgpuDeviceCreateBindGroupLayout(webgpu_device, &bind_group_layout_desc);
    if (!layout) {
      return nullptr;
    }

    return layout;
  }

  Vec<TextureFormat> Surface::supported_color_formats(const Window &window) {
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

    WGPUSurfaceCapabilities caps{};
    wgpuSurfaceGetCapabilities(wgpu_surface, webgpu_adapter, &caps);
    wgpuSurfaceRelease(wgpu_surface);
    if (surface_count_ == 0) {
      stop_webgpu();
    }

    Vec<TextureFormat> formats{caps.formatCount};
    for (usize i = 0; i < caps.formatCount; i++) {
      TextureFormat fmt = TextureFormat(caps.formats[i]);
      formats.push(fmt);
    }

    return formats;
  }

  Maybe<Surface> Surface::make(const Window &window, SurfaceConfig config) {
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
    surface.config_         = config;
    surface.configure(config);
    return surface;
  }

  Surface::Surface(Surface &&other) noexcept {
    webgpu_surface_       = other.webgpu_surface_;
    config_               = other.config_;
    other.webgpu_surface_ = nullptr;
    other.config_         = {};
  }

  Surface &Surface::operator=(Surface &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    if (webgpu_surface_) {
      surface_count_--;
      wgpuSurfaceUnconfigure((WGPUSurface) webgpu_surface_);
      wgpuSurfaceRelease((WGPUSurface) webgpu_surface_);
      if (surface_count_ == 0) {
        stop_webgpu();
      }
    }

    webgpu_surface_       = other.webgpu_surface_;
    config_               = other.config_;
    other.webgpu_surface_ = nullptr;
    other.config_         = {};

    return *this;
  }

  Surface::~Surface() {
    if (webgpu_surface_) {
      surface_count_--;
      wgpuSurfaceUnconfigure((WGPUSurface) webgpu_surface_);
      wgpuSurfaceRelease((WGPUSurface) webgpu_surface_);
      if (surface_count_ == 0) {
        stop_webgpu();
      }
    }
  }

  void *Surface::ptr() const { return webgpu_surface_; }

  TextureFormat Surface::color_format() const { return config_.color_format; }

  void Surface::configure(SurfaceConfig config) {
    configure_surface((WGPUSurface) webgpu_surface_, webgpu_adapter, webgpu_device, config);
    config_ = config;
  }

  void Surface::present() const { wgpuSurfacePresent((WGPUSurface) webgpu_surface_); }

  Maybe<RenderPipeline> RenderPipeline::compile(RenderPipelineConfig config) {
    ASSERT(is_webgpu_initialized(), "WebGPU not initialized");
    ASSERT(config.multisample_count == 1 || config.multisample_count == 4, "Unsupported multisample count");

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
    color_target_state.format = (WGPUTextureFormat) config.color_format;
    color_target_state.blend  = &blend_state;
    color_target_state.writeMask =
        config.write_mask.r * WGPUColorWriteMask_Red | config.write_mask.g * WGPUColorWriteMask_Green |
        config.write_mask.b * WGPUColorWriteMask_Blue | config.write_mask.a * WGPUColorWriteMask_Alpha;

    WGPUDepthStencilState depth_stencil_state{};
    depth_stencil_state.format              = (WGPUTextureFormat) config.depth_format;
    depth_stencil_state.depthWriteEnabled   = config.depth_write ? WGPUOptionalBool_True : WGPUOptionalBool_False;
    depth_stencil_state.depthCompare        = (WGPUCompareFunction) config.depth_compare;
    depth_stencil_state.stencilReadMask     = 0;
    depth_stencil_state.stencilWriteMask    = 0;
    depth_stencil_state.depthBias           = 0;
    depth_stencil_state.depthBiasSlopeScale = 0;
    depth_stencil_state.depthBiasClamp      = 0;
    depth_stencil_state.stencilBack         = {};
    depth_stencil_state.stencilFront        = {};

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

    WGPUMultisampleState multisample_state{};
    multisample_state.count                  = config.multisample_count;
    multisample_state.mask                   = 0xFFFFFFFF;
    multisample_state.alphaToCoverageEnabled = false;

    WGPUBindGroupLayout bind_group_layouts[4]{};
    bind_group_layouts[0] = (WGPUBindGroupLayout) config.bind_group0.into_webgpu();
    bind_group_layouts[1] = (WGPUBindGroupLayout) config.bind_group1.into_webgpu();
    bind_group_layouts[2] = (WGPUBindGroupLayout) config.bind_group2.into_webgpu();
    bind_group_layouts[3] = (WGPUBindGroupLayout) config.bind_group3.into_webgpu();

    WGPUPipelineLayoutDescriptor layout_desc{};
    layout_desc.bindGroupLayoutCount = 4;
    layout_desc.bindGroupLayouts     = bind_group_layouts;
    WGPUPipelineLayout layout        = wgpuDeviceCreatePipelineLayout(webgpu_device, &layout_desc);

    WGPURenderPipelineDescriptor render_pipeline_desc{};
    render_pipeline_desc.vertex    = vertex_state;
    render_pipeline_desc.primitive = primitive_state;
    render_pipeline_desc.fragment  = nullptr;
    if (config.fragment) {
      render_pipeline_desc.fragment = &fragment_state;
    }

    render_pipeline_desc.multisample  = multisample_state;
    render_pipeline_desc.layout       = layout;
    render_pipeline_desc.depthStencil = nullptr;
    if (config.depth_enabled) {
      render_pipeline_desc.depthStencil = &depth_stencil_state;
    }

    WGPURenderPipeline pipeline = wgpuDeviceCreateRenderPipeline(webgpu_device, &render_pipeline_desc);

    wgpuShaderModuleRelease(shader_module);
    for (auto l: bind_group_layouts) {
      wgpuBindGroupLayoutRelease(l);
    }

    wgpuPipelineLayoutRelease(layout);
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

    if (webgpu_pipeline_) {
      wgpuRenderPipelineRelease((WGPURenderPipeline) webgpu_pipeline_);
      ;
    }

    webgpu_pipeline_       = other.webgpu_pipeline_;
    other.webgpu_pipeline_ = nullptr;

    return *this;
  }

  RenderPipeline::~RenderPipeline() {
    if (webgpu_pipeline_) {
      wgpuRenderPipelineRelease((WGPURenderPipeline) webgpu_pipeline_);
      ;
    }
  }

  void *RenderPipeline::ptr() const { return webgpu_pipeline_; }

  Maybe<Buffer> Buffer::make(BufferConfig config) {
    ASSERT(is_webgpu_initialized(), "WebGPU not initialized");

    WGPUBufferDescriptor desc{};
    desc.size             = config.size;
    desc.mappedAtCreation = false;
    desc.usage            = config.copy_dst * WGPUBufferUsage_CopyDst | config.copy_src * WGPUBufferUsage_CopySrc |
                 config.vertex * WGPUBufferUsage_Vertex | config.index * WGPUBufferUsage_Index |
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

    if (webgpu_buffer_) {
      wgpuBufferRelease((WGPUBuffer) webgpu_buffer_);
    }

    webgpu_buffer_       = other.webgpu_buffer_;
    config_              = other.config_;
    other.webgpu_buffer_ = nullptr;
    other.config_        = {};

    return *this;
  }

  Buffer::~Buffer() {
    if (webgpu_buffer_) {
      wgpuBufferRelease((WGPUBuffer) webgpu_buffer_);
    }
  }

  void *Buffer::ptr() const { return webgpu_buffer_; }

  usize Buffer::size() const { return wgpuBufferGetSize((WGPUBuffer) webgpu_buffer_); }

  bool Buffer::is_writable() const { return config_.copy_dst; }

  bool Buffer::is_readable() const { return config_.copy_src; }

  bool Buffer::is_vertex() const { return config_.vertex; }

  bool Buffer::is_index() const { return config_.index; }

  bool Buffer::is_uniform() const { return config_.uniform; }

  void Buffer::write(const void *data, usize size, usize offset) const {
    wgpuQueueWriteBuffer(webgpu_queue, (WGPUBuffer) webgpu_buffer_, offset, data, size);
  }

  Maybe<Texture> Texture::target(const Surface &surface) {
    WGPUSurfaceTexture result{};
    wgpuSurfaceGetCurrentTexture((WGPUSurface) surface.ptr(), &result);
    if (result.status != WGPUSurfaceGetCurrentTextureStatus_SuccessOptimal) {
      return {};
    }

    WGPUTexture   target = result.texture;
    TextureConfig config{
        .width             = wgpuTextureGetWidth(target),
        .height            = wgpuTextureGetHeight(target),
        .format            = surface.color_format(),
        .multisample_count = 1,
        .mip_level_count   = 1,
        .binding           = false,
        .copy_dst          = false,
        .copy_src          = false,
        .render            = true,
    };

    Texture tex{};
    tex.webgpu_texture_ = target;
    tex.config_         = config;
    return tex;
  }

  Maybe<Texture> Texture::make(TextureConfig config) {
    ASSERT(is_webgpu_initialized(), "WebGPU not initialized");

    WGPUTextureDescriptor desc{};
    desc.dimension     = WGPUTextureDimension_2D;
    desc.size          = {.width = config.width, .height = config.height, .depthOrArrayLayers = config.layer_count};
    desc.sampleCount   = config.multisample_count;
    desc.mipLevelCount = config.mip_level_count;
    desc.format        = (WGPUTextureFormat) config.format;
    desc.usage         = config.binding * WGPUTextureUsage_TextureBinding | config.copy_dst * WGPUTextureUsage_CopyDst |
                 config.copy_src * WGPUTextureUsage_CopySrc | config.render * WGPUTextureUsage_RenderAttachment;
    WGPUTexture texture = wgpuDeviceCreateTexture(webgpu_device, &desc);
    if (!texture) {
      return {};
    }

    Texture tex{};
    tex.webgpu_texture_ = texture;
    tex.config_         = config;
    return tex;
  }

  Maybe<Texture> Texture::white(TextureConfig config) { return single_color(config, Color4u8::white()); }

  Maybe<Texture> Texture::black(TextureConfig config) { return single_color(config, Color4u8::black()); }

  Maybe<Texture> Texture::single_color(TextureConfig config, Color4u8 color) {
    Maybe tex = make(config);
    if (!tex) {
      return {};
    }

    Vec<Color4u8> pixels = Vec<Color4u8>(config.width * config.height);
    pixels.resize(config.width * config.height, color);

    TextureWriteConfig cfg{
        .pixel_count    = config.width * config.height,
        .pixels_per_row = config.width,
    };

    tex->write(pixels.ptr(), cfg);
    return tex;
  }

  Texture::Texture(Texture &&other) noexcept {
    webgpu_texture_       = other.webgpu_texture_;
    config_               = other.config_;
    other.webgpu_texture_ = nullptr;
    other.config_         = {};
  }

  Texture &Texture::operator=(Texture &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    if (webgpu_texture_) {
      wgpuTextureRelease((WGPUTexture) webgpu_texture_);
    }

    webgpu_texture_       = other.webgpu_texture_;
    config_               = other.config_;
    other.webgpu_texture_ = nullptr;
    other.config_         = {};

    return *this;
  }

  Texture::~Texture() {
    if (webgpu_texture_) {
      wgpuTextureRelease((WGPUTexture) webgpu_texture_);
    }
  }

  void *Texture::ptr() const { return webgpu_texture_; }

  u32 Texture::width() const { return config_.width; }

  u32 Texture::height() const { return config_.height; }

  u32 Texture::layer_count() const { return config_.layer_count; }

  TextureFormat Texture::format() const { return config_.format; }

  u8 Texture::format_size() const { return WebGPU::format_size(config_.format); }

  u8 Texture::multisample_count() const { return config_.multisample_count; }

  u8 Texture::mip_level_count() const { return config_.mip_level_count; }

  void Texture::write(const void *pixel_data, TextureWriteConfig config) const {
    // Arguments telling which part of the texture we upload to
    // (together with the last argument of writeTexture)
    WGPUTexelCopyTextureInfo dest{};
    dest.texture  = (WGPUTexture) webgpu_texture_;
    dest.mipLevel = config.mip_level;
    dest.origin   = {.x = config.origin_x, .y = config.origin_y, .z = config.layer};
    dest.aspect   = WGPUTextureAspect_All;

    // Arguments telling how the C++ side pixel memory is laid out
    WGPUTexelCopyBufferLayout source{};
    source.offset       = config.pixel_offset;
    source.bytesPerRow  = config.pixels_per_row * format_size();
    source.rowsPerImage = config.pixel_count / config.pixels_per_row;

    if (config.aspect_x == 0) {
      config.aspect_x = config.pixels_per_row;
    }

    if (config.aspect_y == 0) {
      config.aspect_y = config.pixel_count / config.pixels_per_row;
    }

    WGPUExtent3D write_size{
        .width              = config.aspect_x,
        .height             = config.aspect_y,
        .depthOrArrayLayers = 1,
    };

    wgpuQueueWriteTexture(webgpu_queue, &dest, pixel_data, config.pixel_count * format_size(), &source, &write_size);
  }

  Maybe<TextureView> TextureView::make(const Texture &texture, TextureViewConfig config) {
    WGPUTextureViewDescriptor view_desc{};
    view_desc.aspect          = WGPUTextureAspect_All;
    view_desc.baseArrayLayer  = config.array_layer;
    view_desc.arrayLayerCount = texture.layer_count();
    view_desc.baseMipLevel    = config.mip_level;
    view_desc.mipLevelCount   = texture.mip_level_count();
    view_desc.dimension       = (WGPUTextureViewDimension) config.dimension;
    view_desc.format = (WGPUTextureFormat) (config.format == TextureFormat::None ? texture.format() : config.format);
    view_desc.usage  = wgpuTextureGetUsage((WGPUTexture) texture.ptr());
    WGPUTextureView view = wgpuTextureCreateView((WGPUTexture) texture.ptr(), &view_desc);
    if (!view) {
      return {};
    }

    TextureView texture_view{};
    texture_view.webgpu_view_ = view;
    texture_view.config_      = config;
    return texture_view;
  }

  TextureView::TextureView(TextureView &&other) noexcept {
    webgpu_view_       = other.webgpu_view_;
    config_            = other.config_;
    other.webgpu_view_ = nullptr;
    other.config_      = {};
  }

  TextureView &TextureView::operator=(TextureView &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    if (webgpu_view_) {
      wgpuTextureViewRelease((WGPUTextureView) webgpu_view_);
    }

    webgpu_view_       = other.webgpu_view_;
    config_            = other.config_;
    other.webgpu_view_ = nullptr;
    other.config_      = {};

    return *this;
  }

  TextureView::~TextureView() {
    if (!webgpu_view_) {
      return;
    }

    wgpuTextureViewRelease((WGPUTextureView) webgpu_view_);
  }

  void *TextureView::ptr() const { return webgpu_view_; }

  Maybe<Sampler> Sampler::make(SamplerConfig config) {
    WGPUSamplerDescriptor desc{};
    desc.addressModeU  = (WGPUAddressMode) config.address_mode_u;
    desc.addressModeV  = (WGPUAddressMode) config.address_mode_v;
    desc.addressModeW  = (WGPUAddressMode) config.address_mode_w;
    desc.magFilter     = (WGPUFilterMode) config.mag_filter;
    desc.minFilter     = (WGPUFilterMode) config.min_filter;
    desc.mipmapFilter  = (WGPUMipmapFilterMode) config.mipmap_filter;
    desc.lodMinClamp   = 0.0f;
    desc.lodMaxClamp   = f32(config.mip_level_count);
    desc.compare       = (WGPUCompareFunction) config.compare_func;
    desc.maxAnisotropy = 1;

    WGPUSampler sampler = wgpuDeviceCreateSampler(webgpu_device, &desc);
    if (!sampler) {
      return {};
    }

    Sampler out{};
    out.webgpu_sampler_ = sampler;
    return out;
  }

  Sampler::Sampler(Sampler &&other) noexcept {
    webgpu_sampler_       = other.webgpu_sampler_;
    other.webgpu_sampler_ = nullptr;
  }

  Sampler &Sampler::operator=(Sampler &&other) noexcept {
    if (this == &other) {
      return *this;
    }

    if (webgpu_sampler_) {
      wgpuSamplerRelease((WGPUSampler) webgpu_sampler_);
    }

    webgpu_sampler_       = other.webgpu_sampler_;
    other.webgpu_sampler_ = nullptr;

    return *this;
  }

  Sampler::~Sampler() {
    if (webgpu_sampler_) {
      wgpuSamplerRelease((WGPUSampler) webgpu_sampler_);
    }
  }

  void *Sampler::ptr() const { return webgpu_sampler_; }

  void RenderView::set_color(TextureView &color) { target_ = &color; }

  void RenderView::set_depth(TextureView &depth) { depth_ = &depth; }

  void RenderView::set_msaa(TextureView &msaa) { msaa_ = &msaa; }

  const TextureView *RenderView::color() const { return target_; }

  const TextureView *RenderView::depth() const { return depth_; }

  const TextureView *RenderView::msaa() const { return msaa_; }

  BindGroup BindGroup::begin(const BindGroupLayout &layout) {
    return BindGroup{
        .layout = layout,
    };
  }

  BindGroup &BindGroup::uniform(usize slot, Buffer &buffer, usize offset, usize size) {
    if (size == 0) {
      size = buffer.size();
    }

    ASSERT(layout.has_uniform(slot), "Slot does not exist");
    uniforms.push({.binding = slot, .buffer = &buffer, .offset = offset, .size = size});

    return *this;
  }

  BindGroup &BindGroup::texture(usize slot, TextureView &texture) {
    ASSERT(layout.has_texture(slot), "Slot does not exist");
    textures.push({
        .binding = slot,
        .texture = &texture,
    });

    return *this;
  }

  BindGroup &BindGroup::sampler(usize slot, Sampler &sampler) {
    ASSERT(layout.has_sampler(slot), "Slot does not exist");
    samplers.push({
        .binding = slot,
        .sampler = &sampler,
    });

    return *this;
  }

  void *BindGroup::into_webgpu() const {
    if (!is_webgpu_initialized()) {
      return nullptr;
    }

    auto webgpu_layout = (WGPUBindGroupLayout) layout.into_webgpu();
    if (!webgpu_layout) {
      return nullptr;
    }

    Vec<WGPUBindGroupEntry> entries{};
    entries.reserve(uniforms.len() + textures.len() + samplers.len());

    for (auto [binding, buffer, offset, size]: uniforms) {
      WGPUBindGroupEntry entry{};
      entry.binding = binding;
      entry.buffer  = (WGPUBuffer) buffer->ptr();
      entry.offset  = offset;
      entry.size    = size;
      entries.push(entry);
    }

    for (auto [binding, texture]: textures) {
      WGPUBindGroupEntry entry{};
      entry.binding     = binding;
      entry.textureView = (WGPUTextureView) texture->ptr();
      entries.push(entry);
    }

    for (auto [binding, sampler]: samplers) {
      WGPUBindGroupEntry entry{};
      entry.binding = binding;
      entry.sampler = (WGPUSampler) sampler->ptr();
      entries.push(entry);
    }

    WGPUBindGroupDescriptor desc{};
    desc.layout                     = webgpu_layout;
    desc.entryCount                 = entries.len();
    desc.entries                    = entries.ptr();
    WGPUBindGroup webgpu_bind_group = wgpuDeviceCreateBindGroup(webgpu_device, &desc);
    wgpuBindGroupLayoutRelease(webgpu_layout);
    if (!webgpu_bind_group) {
      return nullptr;
    }

    return webgpu_bind_group;
  }

  Maybe<RenderPass> RenderPass::begin(const RenderView &view, RenderPassConfig config) {
    ASSERT(is_webgpu_initialized(), "WebGPU not initialized");

    WGPUCommandEncoderDescriptor command_encoder_desc{};
    WGPUCommandEncoder           command_encoder = wgpuDeviceCreateCommandEncoder(webgpu_device, &command_encoder_desc);
    if (!command_encoder) {
      return {};
    }

    auto [r, g, b, a] = config.clear_color.normalized();

    WGPURenderPassDescriptor render_pass_desc{};
    render_pass_desc.colorAttachmentCount   = 0;
    render_pass_desc.colorAttachments       = nullptr;
    render_pass_desc.depthStencilAttachment = nullptr;

    WGPURenderPassColorAttachment color_attachment{};
    if (config.color_attach) {
      if (!view.color()) {
        return {};
      }

      color_attachment.clearValue = WGPUColor{.r = r, .g = g, .b = b, .a = a};
      color_attachment.loadOp     = config.load.color_attach ? WGPULoadOp_Clear : WGPULoadOp_Load;
      color_attachment.storeOp    = config.store.color_attach ? WGPUStoreOp_Store : WGPUStoreOp_Discard;
      color_attachment.depthSlice = WGPU_DEPTH_SLICE_UNDEFINED;
      if (view.msaa()) {
        color_attachment.view          = (WGPUTextureView) view.msaa()->ptr();
        color_attachment.resolveTarget = (WGPUTextureView) view.color()->ptr();
      } else {
        color_attachment.view          = (WGPUTextureView) view.color()->ptr();
        color_attachment.resolveTarget = nullptr;
      }

      render_pass_desc.colorAttachmentCount = 1;
      render_pass_desc.colorAttachments     = &color_attachment;
    }

    WGPURenderPassDepthStencilAttachment depth_stencil_attachment{};
    if (config.depth_attach) {
      if (!view.depth()) {
        return {};
      }

      depth_stencil_attachment.view              = (WGPUTextureView) view.depth()->ptr();
      depth_stencil_attachment.depthClearValue   = config.clear_depth;
      depth_stencil_attachment.depthLoadOp       = config.load.depth_attach ? WGPULoadOp_Clear : WGPULoadOp_Load;
      depth_stencil_attachment.depthStoreOp      = config.store.depth_attach ? WGPUStoreOp_Store : WGPUStoreOp_Discard;
      depth_stencil_attachment.depthReadOnly     = !config.depth_write;
      depth_stencil_attachment.stencilClearValue = 0;
      depth_stencil_attachment.stencilReadOnly   = true;

      render_pass_desc.depthStencilAttachment = &depth_stencil_attachment;
    }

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

    if (webgpu_render_pass_encoder_) {
      wgpuRenderPassEncoderRelease((WGPURenderPassEncoder) webgpu_render_pass_encoder_);
    }
    if (webgpu_command_encoder_) {
      wgpuCommandEncoderRelease((WGPUCommandEncoder) webgpu_command_encoder_);
    }

    webgpu_command_encoder_           = other.webgpu_command_encoder_;
    webgpu_render_pass_encoder_       = other.webgpu_render_pass_encoder_;
    other.webgpu_command_encoder_     = nullptr;
    other.webgpu_render_pass_encoder_ = nullptr;

    return *this;
  }

  RenderPass::~RenderPass() {
    if (webgpu_render_pass_encoder_) {
      wgpuRenderPassEncoderRelease((WGPURenderPassEncoder) webgpu_render_pass_encoder_);
    }
    if (webgpu_command_encoder_) {
      wgpuCommandEncoderRelease((WGPUCommandEncoder) webgpu_command_encoder_);
    }
  }

  RenderPass &RenderPass::set_pipeline(const RenderPipeline &pipeline) {
    wgpuRenderPassEncoderSetPipeline((WGPURenderPassEncoder) webgpu_render_pass_encoder_,
                                     (WGPURenderPipeline) pipeline.ptr());

    return *this;
  }

  RenderPass &RenderPass::set_vertex_buffer(usize slot, const Buffer &buffer) {
    ASSERT(buffer.is_vertex(), "Invalid parameter");
    wgpuRenderPassEncoderSetVertexBuffer((WGPURenderPassEncoder) webgpu_render_pass_encoder_, slot,
                                         (WGPUBuffer) buffer.ptr(), 0, wgpuBufferGetSize((WGPUBuffer) buffer.ptr()));

    return *this;
  }

  RenderPass &RenderPass::set_index_buffer(const Buffer &buffer, IndexFormat format) {
    ASSERT(buffer.is_index(), "Invalid parameter");
    wgpuRenderPassEncoderSetIndexBuffer((WGPURenderPassEncoder) webgpu_render_pass_encoder_, (WGPUBuffer) buffer.ptr(),
                                        (WGPUIndexFormat) format, 0, wgpuBufferGetSize((WGPUBuffer) buffer.ptr()));

    return *this;
  }

  RenderPass &RenderPass::set_bind_group(usize idx, const BindGroup &bind_group) {
    auto webgpu_bind_group = (WGPUBindGroup) bind_group.into_webgpu();
    wgpuRenderPassEncoderSetBindGroup((WGPURenderPassEncoder) webgpu_render_pass_encoder_, idx, webgpu_bind_group, 0,
                                      nullptr);

    wgpuBindGroupRelease(webgpu_bind_group);
    return *this;
  }

  RenderPass &RenderPass::draw_indexed(usize idx_count, usize first_idx) {
    wgpuRenderPassEncoderDrawIndexed((WGPURenderPassEncoder) webgpu_render_pass_encoder_, idx_count, 1, first_idx, 0,
                                     0);

    return *this;
  }

  RenderPass &RenderPass::draw(usize vertex_count, usize first_vertex) {
    wgpuRenderPassEncoderDraw((WGPURenderPassEncoder) webgpu_render_pass_encoder_, vertex_count, 1, first_vertex, 0);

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
    wgpuCommandBufferRelease(cmd_buf);
  }


} // namespace Flock::Graphics::WebGPU
