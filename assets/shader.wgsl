struct VSIn {
  @location(0) pos  : vec3f,
  @location(1) norm : vec3f,
  @location(2) uv   : vec2f,
}

struct VSOut {
  @builtin(position) pos  : vec4f,
  @location(0)       norm : vec3f,
  @location(1)       uv   : vec2f,
  @location(2)       model_pos : vec3f,
}

struct VSParams {
  mvp : mat4x4f,
}

struct FSParams {
  color : vec4f,
}

@group(0) @binding(0) var<uniform> vs_params : VSParams;
@group(0) @binding(1) var<uniform> fs_params : FSParams;
@group(0) @binding(2) var          tex       : texture_2d<f32>;
@group(0) @binding(3) var          smpl      : sampler;

@vertex fn vs_main(in : VSIn) -> VSOut {
  var vs_out : VSOut;
  vs_out.pos  = vec4f(in.pos, 1.0) * vs_params.mvp;
  vs_out.norm = in.norm;
  vs_out.uv   = in.uv;
  vs_out.model_pos = in.pos;
  return vs_out;
}

@fragment fn fs_main(in : VSOut) -> @location(0) vec4<f32> {
  let light = normalize(vec3f(0.2, 0.6, 0.4));
  var diff  = max(dot(normalize(in.norm), light), 0.0);
  let color = textureSample(tex, smpl, in.uv).rgb;
  //let color = in.model_pos.xyz;
  return vec4f(color * (0.25 + diff), 1.0);
}