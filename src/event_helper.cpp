module;

#include <concepts>
#include <ftxui/component/event.hpp>

export module event_helper;

namespace events {

// some api for more ergonomic event handling
// not sure if i want to use this

export {

  template <class Callable>
  concept ftxui_handler = requires(Callable c, ftxui::Event e) {
    { c(e) } -> std::same_as<bool>;
  };

  auto default_handler() {
    return ([](ftxui::Event e) { return false; });
  }
  template <std::invocable<> Callable> auto handle(Callable && f) {
    return ([f = std::forward<Callable>(f)](ftxui::Event e) {
      f();
      return true;
    });
  }

  template <std::invocable<ftxui::Event> Condition> struct event_filter {
    event_filter(Condition &&condition)
        : cond(std::forward<Condition>(condition)) {}
    template <typename Self> auto operator()(this Self &&self, ftxui::Event e) {
      return self.cond(e);
    }
    template <typename Self, ftxui_handler Callable>
    auto operator|(this Self &&self, Callable &&handler) {
      return [self, handler](ftxui::Event e) {
        if (self(e)) {
          return handler(e);
        } else {
          return false;
        }
      };
    }

  private:
    Condition cond;
  };

  const auto is_event(ftxui::Event e) {
    return event_filter([e](ftxui::Event caught) { return caught == e; });
  }

  const auto is_char(char c) {
    return event_filter([c](ftxui::Event e) {
      return e.is_character() && e.character()[0] == c;
    });
  }
}

} // namespace events

namespace custom_events {

}
