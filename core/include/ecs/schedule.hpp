#pragma once

#include "common.hpp"
#include "registry.hpp"
#include "collect/hash_map.hpp"
#include "collect/vec.hpp"

namespace Flock::ECS {
  class World;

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
    static Schedule create();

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
}
