#include "ecs/world.hpp"

namespace Flock::ECS {
  World World::create() {
    World world{};
    return world;
  }

  Entity World::spawn() {
    return registry_.spawn();
  }

  void World::despawn(Entity entity) {
    return registry_.despawn(entity);
  }

  usize World::entity_count() const {
    return registry_.entity_count();
  }

  bool World::is_alive(Entity entity) const {
    return registry_.is_alive(entity);
  }

  bool World::is_dead(Entity entity) const {
    return registry_.is_dead(entity);
  }

  u8 World::get_version(ID entity) const {
    return registry_.get_version(entity);
  }

  Maybe<Entity> World::get_entity(ID entity) const {
    return registry_.get_entity(entity);
  }

  World &World::add_system(Stage stage, WorldSysFunc system) {
    schedule_.add_system(stage, system);
    return *this;
  }

  World &World::add_system(Stage stage, MutWorldSysFunc system) {
    schedule_.add_system(stage, system);
    return *this;
  }

  const Vec<Entity> &World::entities() const {
    return registry_.entities();
  }

  const Vec<usize> &World::entity_ids_with(TypeID type_id) const {
    return registry_.entity_ids_with(type_id);
  }

  void World::execute(Stage stage) {
    schedule_.execute(stage, *this);
  }
}
