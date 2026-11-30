const PI              = 3.14159265359;
const EPSILON         = 0.02;
const MAX_LIGHTS      = 16;
const MIN_ROUGHNESS   = 0.045;

fn distribution_ggx(n_dot_h : f32, roughness : f32) -> f32 {
  let a     = roughness * roughness;
  let a2    = a * a;
  let denom = n_dot_h * n_dot_h * (a2 - 1.0) + 1.0;
  return a2 / (PI * denom * denom);
}

fn geometry_schlick_ggx(n_dot_x : f32, roughness : f32) -> f32 {
  let r = roughness + 1.0;
  let k = (r * r) / 8.0;
  return n_dot_x / (n_dot_x * (1.0 - k) + k);
}

fn geometry_smith(n_dot_v : f32, n_dot_l : f32, roughness : f32) -> f32 {
  return geometry_schlick_ggx(n_dot_v, roughness) *
         geometry_schlick_ggx(n_dot_l, roughness);
}

fn fresnel_schlick(cos_theta : f32, f0 : vec3f) -> vec3f {
  return f0 + (vec3f(1.0) - f0) * pow(clamp(1.0 - cos_theta, 0.0, 1.0), 5.0);
}

fn cook_torrance(n_dot_v : f32, n_dot_l : f32, n_dot_h : f32, roughness : f32, f : vec3f) -> vec3f {
  let d     = distribution_ggx(n_dot_h, roughness);
  let g     = geometry_smith(n_dot_v, n_dot_l, roughness);
  let denom = 4.0 * n_dot_v * n_dot_l + 0.0001;
  return (d * g) * f / denom;
}

fn tonemap_aces(x : vec3f) -> vec3f {
  let a = 2.51;
  let b = 0.03;
  let c = 2.43;
  let d = 0.59;
  let e = 0.14;
  return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}

struct VSIn {
  @location(0) pos  : vec3f,
  @location(1) norm : vec3f,
  @location(2) uv   : vec2f,
}

struct VSOut {
  @builtin(position) pos : vec4f,
  @location(0) world_pos : vec3f,
  @location(1) norm      : vec3f,
  @location(2) uv        : vec2f,
}

struct VSParams {
  model : mat4x4f,
  view  : mat4x4f,
  proj  : mat4x4f,
}

struct FSParams {
  color      : vec4f,
  camera_pos : vec3f,
  ambient    : vec3f,
  roughness  : f32,
  metallic   : f32,
}

struct Light {
  color     : vec3f,
  position  : vec3f,
  intensity : f32,
  range     : f32,
  falloff   : f32,
}

fn radiance(light: Light, world_pos: vec3f) -> vec3f {
  var l = normalize(light.position);
  var attenuation = 1.0;
  if (light.falloff > EPSILON) {
    let to_light = light.position - world_pos;
    let dist     = max(length(to_light), 0.0001);
    l            = to_light / dist;
    attenuation  = pow(saturate(1.0 - dist / max(light.range, 0.0001)), light.falloff);
  }

  return light.color * light.intensity * attenuation;
}

struct LightParams {
  lights : array<Light, MAX_LIGHTS>,
  count  : u32,
}

@group(0) @binding(0) var<uniform> vs_params : VSParams;
@group(0) @binding(1) var<uniform> fs_params : FSParams;
@group(0) @binding(2) var color_tex          : texture_2d<f32>;
@group(0) @binding(3) var color_smpl         : sampler;
@group(0) @binding(4) var roughness_tex      : texture_2d<f32>;
@group(0) @binding(5) var roughness_smpl     : sampler;
@group(0) @binding(6) var metallic_tex       : texture_2d<f32>;
@group(0) @binding(7) var metallic_smpl      : sampler;

@group(1) @binding(0) var<uniform> light_params : LightParams;

@vertex fn vs_main(in : VSIn) -> VSOut {
  var o : VSOut;
  let world = vec4f(in.pos, 1.0) * vs_params.model;

  o.pos       = world * vs_params.view * vs_params.proj;
  o.world_pos = world.xyz;
  o.norm      = (vec4f(in.norm, 0.0) * vs_params.model).xyz;
  o.uv        = in.uv;
  return o;
}

@fragment fn fs_main(in : VSOut) -> @location(0) vec4f {
  let albedo    = fs_params.color.rgb * textureSample(color_tex, color_smpl, in.uv).rgb;
  let roughness = clamp(fs_params.roughness * textureSample(roughness_tex, roughness_smpl, in.uv).r, MIN_ROUGHNESS, 1.0);
  let metallic  = clamp(fs_params.metallic * textureSample(metallic_tex, metallic_smpl, in.uv).r, 0.0, 1.0);

  let v = normalize(fs_params.camera_pos - in.world_pos);
  let n = in.norm;

  var lo = vec3f(0.0);
  for (var i = 0u; i < min(light_params.count, MAX_LIGHTS); i++) {
    let light = light_params.lights[i];
    let f0 = mix(vec3f(0.04), albedo, metallic);
    var l = normalize(light.position - in.world_pos);
    if (light.falloff < EPSILON) {
      l = normalize(light.position);
    }

    let h = normalize(l + v);

    let n_dot_l = max(dot(n, l), 0.0);
    let n_dot_h = max(dot(n, h), 0.0);
    let n_dot_v = max(dot(n, v), 0.0);
    let h_dot_v = max(dot(h, v), 0.0);

    let f       = fresnel_schlick(h_dot_v, f0);
    let spec    = cook_torrance(n_dot_v, n_dot_l, n_dot_h, roughness, f);
    let kd      = (vec3f(1.0) - f) * (1.0 - metallic);
    let diff    = kd * albedo / PI;
    lo += (diff + spec) * radiance(light, in.world_pos) * n_dot_l;
  }

  lo += fs_params.ambient * albedo * (1.0 - metallic);
  var color = tonemap_aces(lo);
  return vec4f(color, fs_params.color.a);
}