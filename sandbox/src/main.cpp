#include "app.hpp"

using namespace Flock;
using namespace Flock::ECS;

static void init(World &world) {
  world.spawn(
    Transform{
      .position = Vector3f(0.0f, 0.0f, 2.0f),
      .rotation = Quaternion::euler(0.0f, -45.0f, 0.0f),
    },
    MeshRenderer{
      .mesh     = AssetHandle<Mesh>("dragon.obj"),
      .material = AssetHandle<Material>("mat.mat"),
    }
  );

  world.spawn(
    DirectLight{
      .direction = -Vector3f(0.2f, 0.6f, -0.4f).normalized(),
      .color     = Color3u8(255, 160, 40),
      .intensity = 3.0f,
      .range     = 10.0f,
    }
  );

  world.spawn(
    DirectLight{
      .direction = -Vector3f(-0.2f, 0.6f, 0.4f).normalized(),
      .color     = Color3u8(40, 160, 255),
      .intensity = 3.0f,
      .range     = 10.0f,
    }
  );
}

static void rotate(World &world, Entity entity) {
  world.get<Transform>(entity)->rotation *= Quaternion::euler(0.0f, 60.0f * world.get_resource<Clock>()->delta_time(), 0.0f);
}

i32 main() {
  App::make({})
      .get()
      .add_plugin<RenderPlugin>()
      .add_system(Stage::Start, init)
      .add_system<Transform>(Stage::Update, rotate)
      .run();
}
