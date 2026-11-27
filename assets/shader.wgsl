struct VSIn {
  @location(0) pos  : vec3f,
  @location(1) norm : vec3f,
  @location(2) uv   : vec2f,
}

struct VSOut {
  @builtin(position) pos  : vec4f,
  @location(0)       norm : vec3f,
  @location(1)       uv   : vec2f,
}

struct VSParams {
  model : mat4x4f,
  view  : mat4x4f,
  proj  : mat4x4f,
}

struct FSParams {
  color     : vec4f,
  roughness : f32,
  metallic  : f32,
}

@group(0) @binding(0) var<uniform> vs_params : VSParams;
@group(0) @binding(1) var<uniform> fs_params : FSParams;
@group(0) @binding(2) var color_tex          : texture_2d<f32>;
@group(0) @binding(3) var color_smpl         : sampler;

@vertex fn vs_main(in : VSIn) -> VSOut {
  var vs_out : VSOut;
  vs_out.pos  = vec4f(in.pos, 1.0) * vs_params.model * vs_params.view * vs_params.proj;
  vs_out.norm = in.norm;
  vs_out.uv   = in.uv;
  return vs_out;
}

@fragment fn fs_main(in : VSOut) -> @location(0) vec4<f32> {
  let light = normalize(vec3f(0.2, 0.6, 0.4));
  var diff  = max(dot(normalize(in.norm), light), 0.0);
  let color = fs_params.color * textureSample(color_tex, color_smpl, in.uv);
  return vec4f(color.rgb * (0.25 + diff), 1.0);
}