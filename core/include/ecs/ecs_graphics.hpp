#pragma once

#include "common.hpp"
#include "asset/asset.hpp"
#include "graphics/graphics.hpp"

namespace Flock::ECS {
  struct FLK_API PointLight {
    f32 intensity = 1.0f;
    f32 range     = 1.0f;
    f32 falloff   = 1.0f;
  };

  struct FLK_API DirectLight {
    Vector3f direction = {};
    f32      intensity = 1.0f;
    f32      range     = 1.0f;
  };

  struct FLK_API Camera {
    Transform  transform  = {};
    Projection projection = Projection::Perspective;
    f32        near       = 0.1f;
    f32        far        = 100.0f;

    union {
      f32 size;
      f32 fov_y = 60.0f;
    };
  };

  struct FLK_API MeshRenderer {
    AssetHandle<Mesh>     mesh     = {};
    AssetHandle<Material> material = {};
  };

  struct FLK_API RenderCommand {
    Matrix4f     transform = {};
    MeshRenderer renderer  = {};
  };

  struct FLK_API RenderScene {
    Vec<RenderCommand> opaque      = {};
    Vec<RenderCommand> transparent = {};
    Vec<Light>         lights      = {};
  };
}
