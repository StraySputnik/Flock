#pragma once

#include "common.hpp"
#include "registry.hpp"
#include "schedule.hpp"

namespace Flock::ECS {
  class FLK_API World {
    Registry registry_ = Registry::create();
    Schedule schedule_ = Schedule::create();

  public:
    static World create();

    template<typename... Args>
    void register_comps() {
      (registry_.register_comp<Args>(), ...);
    }

    template<typename T>
    void register_comp() {
      registry_.register_comp<T>();
    }

    template<typename T>
    void add_resource(T resource = {}) {
      registry_.add_resource(resource);
    }

    template<typename T>
    T *get_resource() {
      return registry_.get_resource<T>();
    }

    template<typename T>
    const T *get_resource() const {
      return registry_.get_resource<T>();
    }

    template<typename T>
    bool has_resource() const {
      return registry_.has_resource<T>();
    }

    template<typename T>
    void remove_resource() {
      registry_.remove_resource<T>();
    }

    Entity              spawn();
    void                despawn(Entity entity);
    usize entity_count() const;

    template<typename... Args>
    Entity spawn() {
      const Entity e = spawn();
      (add<Args>(e), ...);
      return e;
    }

    template<typename... Args>
    Entity spawn(Args... args) {
      const Entity e = spawn();
      (add<Args>(e, args), ...);
      return e;
    }

    bool          is_alive(Entity entity) const;
    bool          is_dead(Entity entity) const;
    u8            get_version(ID entity) const;
    Maybe<Entity> get_entity(ID entity) const;

    template<typename T>
    bool add(Entity entity, const T &component = {}) {
      return registry_.add(entity, component);
    }

    template<typename T>
    T *get(Entity entity) {
      return registry_.get<T>(entity);
    }

    template<typename T>
    const T *get(Entity entity) const {
      return registry_.get<T>(entity);
    }

    template<typename T>
    bool has(Entity entity) const {
      return registry_.has<T>(entity);
    }

    template<typename T>
    void remove(Entity entity) {
      return registry_.remove<T>(entity);
    }

    template<typename T>
    World &add_system(Stage stage, SysFunc system) {
      schedule_.add_system<T>(stage, system);
      return *this;
    }

    template<typename T>
    World &add_system(Stage stage, MutSysFunc system) {
      schedule_.add_system<T>(stage, system);
      return *this;
    }

    World &add_system(Stage stage, WorldSysFunc system);
    World &add_system(Stage stage, MutWorldSysFunc system);

    const Vec<Entity> &entities() const;
    const Vec<usize> & entity_ids_with(TypeID type_id) const;

    void execute(Stage stage);
  };
}
