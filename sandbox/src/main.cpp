#include "app.hpp"
#include "ecs/ecs_common.hpp"
#include "ecs/ecs_graphics.hpp"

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
}

static void rotate(World &world, Entity entity) {
  world.get<Transform>(entity)->rotation *= Quaternion::euler(0.0f, 0.1f, 0.0f);
}

i32 main() {
  App::make({})->add_system(Stage::Start, init).add_system<Transform>(Stage::Update, rotate).run();
}
