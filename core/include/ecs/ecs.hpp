#pragma once

#include "collect/hash_map.hpp"
#include "collect/vec.hpp"
#include "common.hpp"

namespace Flock::ECS {
  class World;

  using ID      = u32;
  using Version = u8;

  static constexpr ID INVALID_ENTITY_ID = MAX_U24;

  struct FLK_API Entity {
    ID      id : 24     = INVALID_ENTITY_ID;
    Version version : 8 = 0;
  };

  enum class Stage : u8 {
    Start,
    Update,
    Render,
    End,
  };

  using SysFunc         = void (*)(const World &, Entity);
  using MutSysFunc      = void (*)(World &, Entity);
  using WorldSysFunc    = void (*)(const World &);
  using MutWorldSysFunc = void (*)(World &);

  class FLK_API IStorage {
  public:
    virtual ~IStorage() = default;

    virtual void              remove(ID idx) = 0;
    virtual const Vec<usize> &sparse() const = 0;
    virtual const Vec<ID>    &dense() const  = 0;
  };

  template<typename T>
  class Storage : public IStorage {
    Vec<usize> sparse_ = {};
    Vec<ID>    dense_  = {};
    Vec<T>     data_   = {};

  public:
    explicit Storage(usize cap = 32) {
      sparse_ = Vec<usize>(cap);
      dense_  = Vec<ID>(cap);
      data_   = Vec<T>(cap);
    }

    void insert(ID idx, T element) {
      if (idx >= sparse_.len()) {
        sparse_.resize(idx + 1, INVALID);
      }

      ASSERT(sparse_[idx] == INVALID, "Insert on an existing element");

      sparse_[idx] = dense_.len();
      dense_.push(idx);
      data_.push(element);
    }

    T *get(ID idx) {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return nullptr;
      }

      return data_.get(sparse_[idx]);
    }

    const T *get(ID idx) const {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return nullptr;
      }

      return data_.get(sparse_[idx]);
    }

    bool has(ID idx) const { return get(idx) != nullptr; }

    void remove(ID idx) override {
      if (idx >= sparse_.len() || sparse_[idx] == INVALID) {
        return;
      }

      usize dense_idx = sparse_[idx];
      if (dense_idx != dense_.len() - 1) {
        sparse_[*dense_.last()] = dense_idx;
      }

      dense_.swap_remove(dense_idx);
      data_.swap_remove(dense_idx);

      sparse_[idx] = INVALID;
    }

    const Vec<usize> &sparse() const override { return sparse_; }

    const Vec<ID> &dense() const override { return dense_; }

    const Vec<T> &data() const { return data_; }
  };

  class FLK_API Registry {
    struct ResourceInterface {
      void (*del)(void *) = nullptr;
    };

    Vec<ID>      dense_         = {};
    Vec<Version> versions_      = {};
    Vec<ID>      dead_entities_ = {};

    Vec<IStorage *>        storages_            = {};
    Vec<void *>            resources_           = {};
    Vec<ResourceInterface> resource_interfaces_ = {};

  public:
    Registry()                                     = default;
    Registry(const Registry &other)                = delete;
    Registry(Registry &&other) noexcept            = default;
    Registry &operator=(const Registry &other)     = delete;
    Registry &operator=(Registry &&other) noexcept = default;
    ~Registry();

    template<typename T>
    void register_comp() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= storages_.len()) {
        storages_.resize(type_id + 1, nullptr);
      } else {
        ASSERT(storages_[type_id] == nullptr, "Component already registered");
      }

      storages_[type_id] = new Storage<T>{};
    }

    template<typename T>
    void unregister_comp() {
      const TypeID type_id = get_type_id<T>();
      if (type_id >= storages_.len()) {
        return;
      }

      delete storages_[type_id];
      storages_[type_id] = nullptr;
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
      resource_interfaces_[type_id].del = [](void *res) { delete static_cast<T *>(res); };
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

    bool          is_alive(Entity entity) const;
    bool          is_dead(Entity entity) const;
    u8            get_version(ID entity) const;
    Maybe<Entity> get_entity(ID entity) const;

    template<typename T>
    Storage<T> &get_storage() {
      const TypeID id = get_type_id<T>();
      ASSERT(id < storages_.len(), "Component is not registered");
      ASSERT(storages_[id] != nullptr, "Component is not registered");
      return *static_cast<Storage<T> *>(storages_[id]);
    }

    template<typename T>
    const Storage<T> &get_storage() const {
      const TypeID id = get_type_id<T>();
      ASSERT(id < storages_.len(), "Component is not registered");
      ASSERT(storages_[id] != nullptr, "Component is not registered");
      return *static_cast<Storage<T> *>(storages_[id]);
    }

    template<typename T>
    bool add(Entity entity, const T &component) {
      if (is_dead(entity)) {
        return false;
      }

      get_storage<T>().insert(entity.id, component);
      return true;
    }

    template<typename T>
    T *get(Entity entity) {
      if (is_dead(entity)) {
        return nullptr;
      }

      return get_storage<T>().get(entity.id);
    }

    template<typename T>
    const T *get(Entity entity) const {
      if (is_dead(entity)) {
        return nullptr;
      }

      return get_storage<T>().get(entity.id);
    }

    template<typename T>
    bool has(Entity entity) const {
      return is_alive(entity) && get_storage<T>().has(entity.id);
    }

    template<typename T>
    void remove(Entity entity) {
      if (is_dead(entity)) {
        return;
      }

      get_storage<T>().remove(entity.id);
    }

    const Vec<ID> &dense() const;
    const Vec<ID> &dense(TypeID type_id) const;
  };

  struct FLK_API System {
    union {
      SysFunc    func = nullptr;
      MutSysFunc mut_func;
    };

    bool   mutating  = false;
    TypeID component = INVALID_TYPE_ID;

    void operator()(World &world, const Entity &entity) const {
      if (mutating) {
        return mut_func(world, entity);
      }

      return func(world, entity);
    }
  };

  struct FLK_API WorldSystem {
    union {
      WorldSysFunc    func = nullptr;
      MutWorldSysFunc mut_func;
    };

    bool mutating = false;

    void operator()(World &world) const {
      if (mutating) {
        return mut_func(world);
      }

      return func(world);
    }
  };

  class FLK_API Schedule {
    HashMap<Stage, Vec<System>> systems_     = {};
    HashMap<Stage, Vec<System>> mut_systems_ = {};

    HashMap<Stage, Vec<WorldSystem>> world_systems_     = {};
    HashMap<Stage, Vec<WorldSystem>> mut_world_systems_ = {};

  public:
    template<typename T>
    Schedule &add_system(Stage stage, SysFunc system) {
      const System sys{
          .func      = system,
          .mutating  = false,
          .component = get_type_id<T>(),
      };

      systems_[stage].push(sys);
      return *this;
    }

    template<typename T>
    Schedule &add_system(Stage stage, MutSysFunc mut_system) {
      const System sys{
          .mut_func  = mut_system,
          .mutating  = true,
          .component = get_type_id<T>(),
      };

      mut_systems_[stage].push(sys);
      return *this;
    }

    Schedule &add_system(Stage stage, WorldSysFunc system);
    Schedule &add_system(Stage stage, MutWorldSysFunc mut_system);

    void execute(Stage stage, World &world);
  };

  class FLK_API World {
    Registry registry_ = {};
    Schedule schedule_ = {};

  public:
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

    Entity spawn();
    void   despawn(Entity entity);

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

    const Vec<ID> &dense() const;
    const Vec<ID> &dense(TypeID type_id) const;

    void execute(Stage stage);
  };
} // namespace Flock::ECS

namespace Flock {
  using EntityID      = ECS::ID;
  using EntityVersion = ECS::Version;
} // namespace Flock
