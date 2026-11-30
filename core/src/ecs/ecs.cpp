#include "ecs/ecs.hpp"

namespace Flock::ECS {
  Registry::~Registry() {
    for (auto storage: storages_) {
      delete storage;
    }

    for (usize i = 0; i < resources_.len(); i++) {
      if (!resources_[i]) {
        continue;
      }

      resource_interfaces_[i].del(resources_[i]);
    }
  }

  Entity Registry::spawn() {
    if (!dead_entities_.is_empty()) {
      const ID id = *dead_entities_.last();
      dead_entities_.pop();
      return {.id = id, .version = versions_[id]};
    }

    versions_.push(0);
    dense_.push(dense_.len());
    return {.id = *dense_.last(), .version = *versions_.last()};
  }

  void Registry::despawn(Entity entity) {
    if (!is_alive(entity)) {
      return;
    }

    versions_[entity.id]++;
    dead_entities_.push(entity.id);

    for (auto &storage: storages_) {
      storage->remove(entity.id);
    }
  }

  bool Registry::is_alive(Entity entity) const {
    if (entity.id >= versions_.len()) {
      return false;
    }

    return entity.version == versions_[entity.id];
  }

  bool Registry::is_dead(Entity entity) const {
    return !is_alive(entity);
  }

  Version Registry::get_version(ID entity) const {
    return versions_[entity];
  }

  Maybe<Entity> Registry::get_entity(ID entity) const {
    if (entity >= versions_.len()) {
      return {};
    }

    return Entity{.id = entity, .version = versions_[entity]};
  }

  const Vec<ID> &Registry::dense() const {
    return dense_;
  }

  const Vec<ID> &Registry::dense(TypeID type_id) const {
    if (type_id == get_type_id<Entity>()) {
      return dense();
    }

    ASSERT(type_id < storages_.len(), "Component is not registered");
    return storages_[type_id]->dense();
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

    for (const auto &sys: systems_[stage]) {
      for (ID id: world.dense(sys.component)) {
        if (!world.get_entity(id)) {
          continue;
        }

        sys(world, world.get_entity(id).get());
      }
    }

    for (const auto &sys: mut_world_systems_[stage]) {
      sys(world);
    }

    for (const auto &sys: mut_systems_[stage]) {
      // The system could be adding entities
      auto dense = world.dense(sys.component);

      for (ID id: dense) {
        if (!world.get_entity(id)) {
          continue;
        }

        sys(world, world.get_entity(id).get());
      }
    }
  }

  Entity World::spawn() {
    return registry_.spawn();
  }

  void World::despawn(Entity entity) {
    return registry_.despawn(entity);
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

  const Vec<ID> &World::dense() const {
    return registry_.dense();
  }

  const Vec<ID> &World::dense(TypeID type_id) const {
    return registry_.dense(type_id);
  }

  void World::execute(Stage stage) {
    schedule_.execute(stage, *this);
  }
}
