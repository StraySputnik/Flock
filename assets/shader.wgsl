struct VSOut {
  @builtin(position) pos    : vec4<f32>,
  @location(0)       normal : vec3<f32>,
  @location(1)       uv     : vec2<f32>,
};

@vertex fn vs_main(in : VSIn) -> VSOut {
  var out : VSOut;
  out.pos    = vec4<f32>(in.pos, 1.0) * vs_params.model * vs_params.view * vs_params.projection;
  out.normal = (vec4<f32>(in.normal, 0.0) * vs_params.model).xyz;
  out.uv     = in.uv;
  return out;
}

@fragment fn fs_main(in : VSOut) -> @location(0) vec4<f32> {
  var diff = 0.0f;
  for (var i : u32 = 0; i < MAX_LIGHTS && i < fs_params.light_count; i++) {
    let light = normalize(fs_params.lights[i].position);
    diff += max(dot(normalize(in.normal), light), 0.0);
  }

  return fs_params.color * (0.25 + diff);
}