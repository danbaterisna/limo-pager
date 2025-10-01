module;
#include <cassert>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <ranges>

export module ui;

import text_viewer;
import virtual_text;
import event_helper;

namespace colors {
using namespace ftxui;

const auto current_line_bg = Color::GrayDark;
const auto current_line_number_fg = Color::Yellow;
const auto line_number_fg = Color::GrayDark;
const auto fold_placeholder_bg = Color::RGB(11, 77, 44); // dark green
}; // namespace colors

namespace ranges = std::ranges;
namespace views = ranges::views;

class pager : public ftxui::ComponentBase {

public:
  pager(text_viewer t) : text(std::move(t)) {}

private:
  int current_line_offset = 0;

  text_viewer text;

  bool OnEvent(ftxui::Event event) override {
    if (event.is_character()) {
      if (event.character() == "j") {
        text.move_cursor_down();
        return true;
      } else if (event.character() == "k") {
        text.move_cursor_up();
        return true;
        // } else if (event.character() == "J") {
        //   text.move_window_down();
        //   return true;
        // } else if (event.character() == "K") {
        //   text.move_window_up();
        //   return true;
      } else if (event.character() == "z") {
        text.toggle_next_fold_on_line();
      }
    }
    return false;
  }

  ftxui::Element Render() override {
    auto viewport = text.render();
    auto render_line_number = [&viewport, this](text_line line) {
      auto element = ftxui::text(std::to_string(line.line_number) + " ");
      if (line.line_number == text.cursor_line_number()) {
        element |= ftxui::color(colors::current_line_number_fg);
      } else {
        element |= ftxui::color(colors::line_number_fg);
      }
      return element;
    };

    ftxui::Elements text_line_numbers = viewport.lines |
                                        views::transform(render_line_number) |
                                        ranges::to<ftxui::Elements>();

    auto render_line = [&viewport, this](text_line line) {
      auto elements = line.chunks
        | std::views::transform([] (virtual_text t) {
            auto element = ftxui::text(t.text);
            if (t.text_style == style::FoldHighlight) {
              element |= ftxui::bgcolor(colors::fold_placeholder_bg);
            }
            return element;
          })
        | std::ranges::to<ftxui::Elements>();

      auto single_line = ftxui::hbox(elements);
      if (line.line_number == text.cursor_line_number()) {
        single_line |= ftxui::bgcolor(colors::current_line_bg);
      }
      return single_line;
    };

    ftxui::Elements text_lines = viewport.lines |
                                 views::transform(render_line) |
                                 ranges::to<ftxui::Elements>();

    auto elements = ftxui::hbox({vbox(text_line_numbers), vbox(text_lines)});
    if (viewport.eof_visible) {
      elements = ftxui::vbox({elements, ftxui::text("[End of file]")});
    }
    return elements;
  }
};

class main_ui {
public:
  ftxui::Component make_component(text_viewer t, const ftxui::ScreenInteractive* screen_) {
    assert(screen_ != nullptr);
    screen = screen_;

    auto top_bar = ftxui::Container::Horizontal({status_display(), command_line()});
    return ftxui::Container::Vertical(
        {top_bar, ftxui::Make<pager>(std::move(t))},
        &vertical_divider_selected)
      | ftxui::CatchEvent([&] (ftxui::Event event) {
        if (event.is_character() && event.character() == "/") {
          current_state = menu_state::Search;
          vertical_divider_selected = 0;
          return true;
        } else if (event.is_character() && event.character() == ":") {
          current_state = menu_state::Command;
          vertical_divider_selected = 0;
        } else if (event == ftxui::Event::Escape && current_state != menu_state::View) {
          current_state = menu_state::View;
          vertical_divider_selected = 1;
          return true;
        }
        return false;
      });
  }

private:
  ftxui::Component status_display() {
    return ftxui::Renderer([&] {
      if (current_state == menu_state::View) {
        return ftxui::text("[VIEW]");
      } else if (current_state == menu_state::Search) {
        return ftxui::text("/SEARCH/");
      } else {
        return ftxui::text(":CMD:");
      }
    });
  }
  ftxui::Component command_line() {
    ftxui::InputOption options;
    options.multiline = false;
    options.transform = [](ftxui::InputState state) {
      state.element |= ftxui::bgcolor(ftxui::Color::Default);
      return state.element;
    };
    auto input = ftxui::Input(options);
    return input;
  }

  enum menu_state { Search, Command, View };

  menu_state current_state = View;
  int vertical_divider_selected = 1;

  // imagine this is a &'a mut and the type was main_ui<'a>...
  const ftxui::ScreenInteractive* screen = nullptr;
};

main_ui ui;

export ftxui::Component main_ui(text_viewer t, const ftxui::ScreenInteractive* screen) {
  return ui.make_component(std::move(t), screen);
}
