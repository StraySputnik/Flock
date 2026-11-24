#pragma once

#include "common.hpp"
#include "storage.hpp"
#include "collect/vec.hpp"

namespace Flock::ECS {
  using ID      = u32;
  using Version = u8;

  static constexpr ID INVALID_ENTITY_ID = MAX_U24;

  struct FLK_API Entity {
    ID      id     : 24 = INVALID_ENTITY_ID;
    Version version: 8  = 0;
  };

  class FLK_API Registry {
    struct StorageInterface {
      void (*             del)(void *)         = nullptr;
      const Vec<usize> &(*dense)(const void *) = nullptr;
    };

    struct ResourceInterface {
      void (*del)(void *) = nullptr;
    };

    Vec<Entity> entities_      = {};
    Vec<ID>     dead_entities_ = {};

    Vec<void *>            storages_            = {};
    Vec<StorageInterface>  storage_interfaces_  = {};
    Vec<void *>            resources_           = {};
    Vec<ResourceInterface> resource_interfaces_ = {};

  public:
    static Registry create() {
      Registry registry{};
      return registry;
    }

    template<typename... Args>
    static Registry create() {
      Registry registry{};
      (registry.register_comp<Args>(), ...);
      return registry;
    }

    Registry() = default;

    Registry(const Registry &other)     = delete;
    Registry(Registry &&other) noexcept = default;

    Registry &operator=(const Registry &other)     = delete;
    Registry &operator=(Registry &&other) noexcept = default;

    ~Registry();

    void release();

    template<typename T>
    void register_comp() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= storages_.len()) {
        storages_.resize(type_id + 1, nullptr);
        storage_interfaces_.resize(type_id + 1, {});
      } else {
        ASSERT(storages_[type_id] != nullptr, "Component already registered");
      }

      storages_[type_id]               = new Storage<T>{};
      storage_interfaces_[type_id].del = [](void *grp) {
        delete static_cast<Storage<T> *>(grp);
      };
      storage_interfaces_[type_id].dense = [](const void *grp) -> const Vec<usize> & {
        return static_cast<const Storage<T> *>(grp)->dense();
      };
    }

    template<typename T>
    void unregister_comp() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= storages_.len()) {
        return;
      }

      storage_interfaces_[type_id].del(storages_[type_id]);
      storages_[type_id]           = nullptr;
      storage_interfaces_[type_id] = {};
    }

    template<typename T>
    void add_resource(T resource = {}) {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= resources_.len()) {
        resources_.resize(type_id + 1, nullptr);
        resource_interfaces_.resize(type_id + 1, {});
      } else {
        ASSERT(resources_[type_id] == nullptr, "Resource already exists");
      }

      resources_[type_id]               = new T(resource);
      resource_interfaces_[type_id].del = [](void *res) {
        delete static_cast<T *>(res);
      };
    }

    template<typename T>
    T *get_resource() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= resources_.len()) {
        return nullptr;
      }

      return static_cast<T *>(resources_[type_id]);
    }

    template<typename T>
    const T *get_resource() const {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= resources_.len()) {
        return nullptr;
      }

      return static_cast<const T *>(resources_[type_id]);
    }

    template<typename T>
    bool has_resource() const {
      return get_resource<T>() != nullptr;
    }

    template<typename T>
    void remove_resource() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= resources_.len()) {
        return;
      }

      delete static_cast<T *>(resources_[type_id]);
      resources_[type_id]           = nullptr;
      resource_interfaces_[type_id] = {};
    }

    Entity spawn();
    void   despawn(Entity entity);

    usize entity_count() const {
      return entities_.len();
    }

    bool          is_alive(Entity entity) const;
    bool          is_dead(Entity entity) const;
    u8            get_version(ID entity) const;
    Maybe<Entity> get_entity(ID entity) const;

    template<typename T>
    Storage<T> &get_group() {
      const TypeID id = get_type_id<T>();
      ASSERT(id < storages_.len(), "Component is not registered");
      ASSERT(storages_[id] != nullptr, "Component is not registered");
      return *static_cast<Storage<T> *>(storages_[get_type_id<T>()]);
    }

    template<typename T>
    const Storage<T> &get_group() const {
      const TypeID id = get_type_id<T>();
      ASSERT(id < storages_.len(), "Component is not registered");
      ASSERT(storages_[id] != nullptr, "Component is not registered");
      return *static_cast<Storage<T> *>(storages_[get_type_id<T>()]);
    }

    template<typename T>
    bool add(Entity entity, const T &component) {
      if (is_dead(entity)) {
        return false;
      }

      get_group<T>().insert(entity.id, component);
      return true;
    }

    template<typename T>
    T *get(Entity entity) {
      if (is_dead(entity)) {
        return nullptr;
      }

      return get_group<T>().get(entity.id);
    }

    template<typename T>
    const T *get(Entity entity) const {
      if (is_dead(entity)) {
        return nullptr;
      }

      return get_group<T>().get(entity.id);
    }

    template<typename T>
    bool has(Entity entity) const {
      return is_alive(entity) && get_group<T>().has(entity.id);
    }

    template<typename T>
    void remove(Entity entity) {
      if (is_dead(entity)) {
        return;
      }

      get_group<T>().remove(entity.id);
    }

    const Vec<Entity> &entities() const;
    const Vec<usize> & entity_ids_with(TypeID type_id) const;
  };
}

namespace Flock {
  using EntityID      = ECS::ID;
  using EntityVersion = ECS::Version;
}
