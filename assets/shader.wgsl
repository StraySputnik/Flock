struct VSParams {
  model      : mat4x4<f32>,
  view       : mat4x4<f32>,
  projection : mat4x4<f32>,
};

@group(0) @binding(0) var<uniform> vs_params : VSParams;

struct VSIn {
  @location(0) pos    : vec3<f32>,
  @location(1) normal : vec3<f32>,
  @location(2) uv     : vec2<f32>,
};

struct VSOut {
  @builtin(position) pos : vec4<f32>,
  @location(0) normal    : vec3<f32>,
  @location(1) uv        : vec2<f32>,
};

@vertex fn vs_main(in : VSIn) -> VSOut {
  var out : VSOut;
  out.pos    = vec4<f32>(in.pos, 1.0) * vs_params.model * vs_params.view * vs_params.projection;
  out.normal = (vec4<f32>(in.normal, 0.0) * vs_params.model).xyz;
  out.uv     = in.uv;
  return out;
}

@fragment fn fs_main(in : VSOut) -> @location(0) vec4<f32> {
  let light = normalize(vec3<f32>(0.4, 1.0, 0.6));
  let diff  = max(dot(normalize(in.normal), light), 0.0);
  let c     = vec3<f32>(0.8) * (0.25 + diff);
  return vec4<f32>(c, 1.0);
}