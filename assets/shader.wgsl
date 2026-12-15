const MAX_LIGHTS = 16u;
const PI = 3.14159265;

struct Camera {
  view_proj : mat4x4<f32>,
  position  : vec3<f32>,
}

struct Light {
  position  : vec3<f32>,
  range     : f32,
  direction : vec3<f32>,
  kind      : u32,
  color     : vec3<f32>,
  intensity : f32,
}

struct LightParams {
  ambient_color : vec3<f32>,
  light_count   : u32,
  lights        : array<Light, MAX_LIGHTS>,
}

struct Material {
  base_color_factor : vec4<f32>,
  metallic_factor   : f32,
  roughness_factor  : f32,
}

struct Object {
  model : mat4x4<f32>,
}

@group(0) @binding(0) var<uniform> camera       : Camera;
@group(0) @binding(1) var<uniform> light_params : LightParams;

@group(1) @binding(0) var<uniform> material : Material;
@group(1) @binding(1) var material_sampler  : sampler;
@group(1) @binding(2) var base_color_tex    : texture_2d<f32>;
@group(1) @binding(3) var metallic_tex      : texture_2d<f32>;
@group(1) @binding(4) var roughness_tex     : texture_2d<f32>;

@group(2) @binding(0) var<uniform> object : Object;

struct VertexIn {
  @location(0) position : vec3<f32>,
  @location(1) normal   : vec3<f32>,
  @location(2) uv       : vec2<f32>,
}

struct VertexOut {
  @builtin(position) clip_position : vec4<f32>,
  @location(0) world_position      : vec3<f32>,
  @location(1) world_normal        : vec3<f32>,
  @location(2) uv                  : vec2<f32>,
}

@vertex
fn vs_main(in : VertexIn) -> VertexOut {
  let world = vec4<f32>(in.position, 1.0) * object.model;

  var out : VertexOut;
  out.clip_position  = world * camera.view_proj;
  out.world_position = world.xyz;
  out.world_normal   = (vec4<f32>(in.normal, 0.0) * object.model).xyz;
  out.uv             = in.uv;
  return out;
}

@fragment
fn fs_main(in : VertexOut) -> @location(0) vec4<f32> {
  let base      = textureSample(base_color_tex, material_sampler, in.uv) * material.base_color_factor;
  let metallic  = textureSample(metallic_tex,   material_sampler, in.uv).r * material.metallic_factor;
  let roughness = max(textureSample(roughness_tex, material_sampler, in.uv).r * material.roughness_factor, 0.04);

  let N = normalize(in.world_normal);
  let V = normalize(camera.position - in.world_position);

  let F0            = mix(vec3<f32>(0.04), base.rgb, metallic);
  let diffuse_color = base.rgb * (1.0 - metallic);

  let a  = roughness * roughness;
  let a2 = a * a;
  let k  = (roughness + 1.0) * (roughness + 1.0) / 8.0;

  var color = light_params.ambient_color * diffuse_color;

  for (var i = 0u; i < light_params.light_count; i++) {
    let light = light_params.lights[i];

    var L     : vec3<f32>;
    var atten : f32 = 1.0;

    if (light.kind == 0u) {
      L = -normalize(light.direction);
    } else {
      let to_light = light.position - in.world_position;
      let dist     = length(to_light);
      L = to_light / dist;
      let falloff = saturate(1.0 - dist / light.range);
      atten = falloff * falloff;
    }

    let H     = normalize(V + L);
    let NdotL = max(dot(N, L), 0.0);
    let NdotV = max(dot(N, V), 1e-4);
    let NdotH = max(dot(N, H), 0.0);
    let VdotH = max(dot(V, H), 0.0);

    // GGX distribution
    let d = NdotH * NdotH * (a2 - 1.0) + 1.0;
    let D = a2 / (PI * d * d);

    // Smith-Schlick geometry
    let G = (NdotL / (NdotL * (1.0 - k) + k)) * (NdotV / (NdotV * (1.0 - k) + k));

    // Schlick fresnel
    let F = F0 + (1.0 - F0) * pow(1.0 - NdotL, 5.0);

    let specular = D * G * F / (4.0 * NdotV * NdotL + 1e-4);
    let diffuse  = (1.0 - F) * diffuse_color / PI;

    color += (diffuse + specular) * light.color * light.intensity * atten * NdotL;
  }

  return vec4<f32>(color, base.a);
}
