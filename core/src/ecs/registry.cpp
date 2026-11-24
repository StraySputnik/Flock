#include "ecs/registry.hpp"

namespace Flock::ECS {
  Registry::~Registry() {
    release();
  }

  void Registry::release() {
    for (usize i = 0; i < storages_.len(); i++) {
      if (!storages_[i]) {
        continue;
      }

      storage_interfaces_[i].del(storages_[i]);
    }

    for (usize i = 0; i < resources_.len(); i++) {
      if (!resources_[i]) {
        continue;
      }

      resource_interfaces_[i].del(resources_[i]);
    }

    storages_.release();
    storage_interfaces_.release();
    entities_.release();
    dead_entities_.release();
    resources_.release();
    resource_interfaces_.release();
  }

  Entity Registry::spawn() {
    if (!dead_entities_.is_empty()) {
      const ID id = *dead_entities_.last();
      dead_entities_.pop();
      return entities_[id];
    }

    entities_.push({.id = ID(entities_.len()), .version = 0});
    return *entities_.last();
  }

  void Registry::despawn(Entity entity) {
    entities_[entity.id].version++;
    dead_entities_.push(entity.id);
  }

  bool Registry::is_alive(Entity entity) const {
    if (entity.id >= entities_.len()) {
      return false;
    }

    return entity.version == entities_[entity.id].version;
  }

  bool Registry::is_dead(Entity entity) const {
    return !is_alive(entity);
  }

  Version Registry::get_version(ID entity) const {
    return entities_[entity].version;
  }

  Maybe<Entity> Registry::get_entity(ID entity) const {
    if (entity >= entities_.len()) {
      return {};
    }

    return Entity{.id = entity, .version = entities_[entity].version};
  }

  const Vec<Entity> &Registry::entities() const {
    return entities_;
  }

  const Vec<usize> &Registry::entity_ids_with(TypeID type_id) const {
    ASSERT(type_id < storage_interfaces_.len(), "Component is not registered");
    ASSERT(storage_interfaces_[type_id].dense != nullptr, "Component is not registered");
    return storage_interfaces_[type_id].dense(storages_[type_id]);
  }
}
