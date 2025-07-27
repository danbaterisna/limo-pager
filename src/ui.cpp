module;
#include <ranges>
#include <ftxui/component/component.hpp>
#include <ftxui/component/event.hpp>
#include <ftxui/dom/elements.hpp>
#include <cassert>

export module ui;

import text_viewer;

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
    
    ftxui::Elements text_line_numbers = viewport.lines
      | views::transform([] (text_line s) {return ftxui::text(std::to_string(s.line_number) + " ");})
      | ranges::to<ftxui::Elements>();
    
    auto render_line = [&viewport] (text_line line) {
      auto element = ftxui::text(line.text);
      if (line.line_number == viewport.cursor_line) {
        element |= ftxui::bgcolor(ftxui::Color::Red);
      }
      return element;
    };

    ftxui::Elements text_lines = viewport.lines
      | views::transform(render_line)
      | ranges::to<ftxui::Elements>();

    auto elements = ftxui::hbox({vbox(text_line_numbers), vbox(text_lines)});
    if (viewport.eof_visible) {
      elements = ftxui::vbox({elements, ftxui::text("[End of file]")});
    }
    return elements;
  }
};

export ftxui::Component main_ui(text_viewer t) { return ftxui::Make<pager>(std::move(t)); }
