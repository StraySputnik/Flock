#pragma once

#include "collect/vec.hpp"
#include "common.hpp"
#include "memory/ref.hpp"

namespace Flock {
  class FLK_API Event {
  public:
    virtual ~Event()                   = default;
    virtual TypeID get_type_id() const = 0;

    template<typename T>
    bool is_type() const {
      return this->get_type_id() == Flock::get_type_id<T>();
    }

    template<typename T>
    T &as() {
      ASSERT(is_type<T>(), "Invalid conversion");
      return *(T *) this;
    }

    template<typename T>
    const T &as() const {
      ASSERT(is_type<T>(), "Invalid consersion");
      return *(const T *) this;
    }
  };

#define EVENT(t)                                                               \
  Flock::TypeID get_type_id() const override { return Flock::get_type_id<t>(); }

  using EventCallback = void (*)(Event *event);
  using CallbackID    = usize;

  class FLK_API EventHandler {
    Vec<OwnedRef<Event>> events_         = {};
    Vec<EventCallback>   callbacks_      = {};
    Vec<CallbackID>      dead_callbacks_ = {};

  public:
    void push(OwnedRef<Event> &&event);
    void dispatch(OwnedRef<Event> &&event);

    CallbackID subscribe(EventCallback callback);
    void       unsubscribe(CallbackID callback_id);

    void handle_events();
  };
} // namespace Flock
