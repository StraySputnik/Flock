#include "ecs/schedule.hpp"

#include "ecs/world.hpp"

namespace Flock::ECS {
  Schedule Schedule::create() {
    Schedule schedule{};
    return schedule;
  }

  Schedule &Schedule::add_system(Stage stage, WorldSysFunc system) {
    const WorldSystem sys{
      .func     = system,
      .mutating = false,
    };

    world_systems_[stage].push(sys);
    return *this;
  }

  Schedule &Schedule::add_system(Stage stage, MutWorldSysFunc mut_system) {
    const WorldSystem sys{
      .mut_func = mut_system,
      .mutating = true,
    };

    mut_world_systems_[stage].push(sys);
    return *this;
  }

  void Schedule::execute(const Stage stage, World &world) {
    for (const auto &sys: world_systems_[stage]) {
      sys(world);
    }

    for (const auto &sys: mut_world_systems_[stage]) {
      sys(world);
    }

    for (const auto &sys: systems_[stage]) {
      if (sys.component == get_type_id<Entity>()) {
        for (const Entity e: world.entities()) {
          sys(world, e);
        }
      } else {
        for (const ID id: world.entity_ids_with(sys.component)) {
          sys(world, *world.get_entity(id));
        }
      }
    }

    for (const auto &sys: mut_systems_[stage]) {
      if (sys.component == get_type_id<Entity>()) {
        for (const Entity e: world.entities()) {
          sys(world, e);
        }
      } else {
        for (const ID id: world.entity_ids_with(sys.component)) {
          sys(world, *world.get_entity(id));
        }
      }
    }
  }
}
