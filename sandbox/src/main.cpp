#include "app.hpp"

using namespace Flock;
using namespace Flock::ECS;

static void init(World &world) {
  world.spawn(
      Transform{
          .position = Vec3f(0.0f, 0.0f, 2.0f),
          .rotation = Quat::euler(0.0f, -45.0f, 0.0f),
      },
      MeshRenderer{
          .mesh     = AssetHandle<Mesh>("dragon.obj"),
          .material = AssetHandle<Material>("mat.mat"),
      });

  world.spawn(
      Transform{
          .rotation = Quat::euler(45.0f, 45.0f, 0.0f),
      },
      DirectLight{
          .color     = Color3u8(255, 255, 255),
          .intensity = 2.0f,
      });
}

static void rotate(World &world, Entity entity) {
  if (!world.has<MeshRenderer>(entity)) {
    return;
  }
  LOG_INF("%d, %d", world.get_resource<InputState>()->cursor_delta().x,
          world.get_resource<InputState>()->cursor_delta().y);
  world.get<Transform>(entity)->rotation *=
      Quat::euler(0.0f,
                  10.0f * world.get_resource<InputState>()->cursor_delta().x *
                      world.get_resource<Clock>()->delta_time(),
                  0.0f);
}

i32 main() {
  App::make({})
      .get()
      .add_plugin<RenderPlugin>()
      .add_system(Stage::Start, init)
      .add_system<Transform>(Stage::Update, rotate)
      .run();
}
