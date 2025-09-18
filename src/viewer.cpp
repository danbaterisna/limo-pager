module;

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <ranges>
#include <string>
#include <vector>

export module text_viewer;
import file;
import config;
import folding;

export class text_line {
public:
  uint32_t line_number;
  std::string text;

  text_line() : line_number{0}, text{} {}
  text_line(uint32_t line_number, std::string text)
      : line_number{line_number}, text(std::move(text)) {}
};

export class text_viewport {
public:
  std::vector<text_line> lines;
  bool eof_visible;
  uint32_t cursor_line;
  uint32_t cursor_column;

  text_viewport() : lines{}, eof_visible(false) {}
  text_viewport(std::vector<text_line> lines, bool eof_visible,
                uint32_t cursor_line, uint32_t cursor_column)
      : lines(std::move(lines)), eof_visible(eof_visible),
        cursor_line(cursor_line), cursor_column(cursor_column) {}
};

// might want to refactor so this class only contains rendering logic
export class text_viewer {
private:
  template <typename Self> auto &&get_fold_db(this Self &&self) {
    return self.file.get_fold_db();
  }

public:
  text_viewer(uint32_t height, uint32_t width, input_file::input_file file,
              config::config_settings cfg = config::config_settings{})
      : window_height(height), window_width(width), window_start_offset(0),
        window_line_start(1), cursor_line(1), cursor_column(1), file(file),
        config(cfg) {

    initialize_line_starts();
  }

  void force_cursor_inside_window() {
    while (!cursor_in_window()) {
      if (cursor_line > window_line_start) {
        move_cursor_up(false);
      } else {
        move_cursor_down(false);
      }
    }
  }

  void force_window_cover_cursor() {
    while (!cursor_in_window()) {
      if (cursor_line > window_line_start) {
        move_window_down(false);
      } else {
        move_window_up(false);
      }
    }
  }

  void move_cursor_down(bool snap_window = true) {
    auto next_line = file.get_loc_map().get_next_virtual_line(
        folding::location(cursor_line, line_start(cursor_line)));
    if (next_line) {
      set_cursor_line(next_line.value(), snap_window);
    }
  }

  void move_cursor_up(bool snap_window = true) {
    auto prev_line = file.get_loc_map().get_prev_virtual_line(
        folding::location(cursor_line, line_start(cursor_line)));
    if (prev_line) {
      set_cursor_line(prev_line.value(), snap_window);
    }
  }

  void move_window_down(bool snap_cursor = true) {
    auto next_line = file.get_loc_map().get_next_virtual_line(
        folding::location(window_line_start, window_start_offset));
    if (next_line) {
      set_window_line(next_line.value(), snap_cursor);
    }
  }

  void move_window_up(bool snap_cursor = true) {
    auto prev_line = file.get_loc_map().get_prev_virtual_line(
        folding::location(window_line_start, window_start_offset));
    if (prev_line) {
      set_window_line(prev_line.value(), snap_cursor);
    }
  }

  // this might need to be changed to account for when the cursor is INSIDE a
  // fold
  void toggle_next_fold_on_line() {
    auto current_line_offset = line_start(cursor_line);
    auto possible_next_fold = get_fold_db()->get_next_fold(current_line_offset);
    if (possible_next_fold.has_value() &&
        get_fold_db()->get_fold(possible_next_fold.value()).start.line_number ==
            cursor_line) {
      get_fold_db()->toggle_fold(possible_next_fold.value());
    }
  }

  // Returns the list of lines visible at the current start point.
  text_viewport render() const {

    std::vector<text_line> lines;
    uint32_t line_to_render = window_line_start;
    uint32_t line_to_stop = virtual_window_end();
    while (line_to_render <= line_count() && line_to_render < line_to_stop) {
      auto [next_line, rendered] = render_single_line(line_to_render);
      lines.push_back(rendered);
      line_to_render = next_line;
    }

    auto adjusted_lines = adjust_for_word_wrap(lines);
    uint32_t last_visible_line =
        (adjusted_lines.empty() ? 0 : adjusted_lines.back().line_number);
    auto line_after_window = file.get_loc_map().get_next_virtual_line(
        folding::location(last_visible_line, line_start(last_visible_line)));

    return text_viewport(adjusted_lines, !line_after_window.has_value(),
                         cursor_line, cursor_column);
  }

private:
  uint32_t virtual_window_end() const {
    uint32_t current_line = window_line_start;
    // TODO account for word wrap here
    for (uint32_t rendered_line_count = 0;
         rendered_line_count < window_height && current_line <= line_count();
         current_line = render_single_line(current_line).first,
                  rendered_line_count++) {
    }
    return current_line;
  }

  uint32_t width_of_text_display(std::vector<text_line> &lines) const {
    // add 1 for the padding between line numbers and the text
    uint32_t max_line_number_length =
        std::ranges::max(lines | std::views::transform([](const text_line &t) {
                           return std::to_string(t.line_number).size();
                         })) +
        1;
    return max_line_number_length <= window_width
               ? window_width - max_line_number_length
               : 0;
  }

  uint32_t height_of_text_display() const { return window_height; }

  std::vector<text_line>
  adjust_for_word_wrap(std::vector<text_line> &lines) const {
    // TODO this makes copies of the underlying text because im skill issue.
    // we'd need to change first, cut up the lines into pieces that fit in a
    // single line
    uint32_t actual_screen_width = width_of_text_display(lines);
    std::vector<text_line> cut_lines;
    for (const text_line &line : lines) {
      // special case for zero-sized lines
      if (line.text.size() == 0) {
        cut_lines.emplace_back(line);
        continue;
      }
      uint32_t current_pos = 0;
      while (current_pos < line.text.size()) {
        // find where to cut the line. this can be past the end, if it all fits,
        // or we need to wrap.
        uint32_t current_cut_before = std::min(
            (uint32_t)line.text.size(), current_pos + actual_screen_width);
        cut_lines.emplace_back(
            line.line_number,
            std::string(line.text.begin() + current_pos,
                        line.text.begin() + current_cut_before));
        current_pos = current_cut_before;
      }
    }
    // then, truncate the list to what's visible on the window
    if (cut_lines.size() > height_of_text_display()) {
      cut_lines.resize(height_of_text_display());
    }
    return cut_lines;
  }

  // returns the line number of the next line after this line is rendered
  // and the line itself. this does not account for things like word wrap
  std::pair<uint32_t, text_line>
  render_single_line(uint32_t starting_line) const {
    // we need to check if there are any folds on this line, and skip them
    // accordingly
    std::string text_content{};
    uint32_t current_line = starting_line,
             current_offset = line_start(starting_line);

    auto render_range = [&](uint32_t start, uint32_t end) {
      uint32_t substr_length = end - start + 1;

      // remove any newlines at the end of the string
      if (file.get_text()[end] == '\n')
        --substr_length;

      text_content += file.get_text().substr(start, substr_length);
      current_offset = end + 1;
      if (end >= line_end(current_line))
        ++current_line;
    };

    while (current_line == starting_line) {
      auto next_fold_id = get_fold_db()->get_next_closed_fold(current_offset);
      // if there is a fold on the current line, and we're not there yet, render
      // until the fold
      if (next_fold_id.has_value() &&
          get_fold_db()->get_fold(*next_fold_id).start.byte_offset >
              current_offset &&
          get_fold_db()->get_fold(*next_fold_id).start.line_number == current_line) {
        render_range(current_offset,
                     get_fold_db()->get_fold(*next_fold_id).start.byte_offset -
                         1);
        continue;
      }
      auto enclosing_fold =
          get_fold_db()->largest_closed_surrounding_fold(current_offset);
      if (enclosing_fold.has_value()) {
        // render the fold itself
        auto next_fold = get_fold_db()->get_fold(*enclosing_fold);
        text_content += "[...]";
        current_offset = next_fold.end.byte_offset + 1;
        current_line = next_fold.end.line_number;
        if (current_offset > line_end(current_line)) {
          ++current_line;
        }
      } else {
        // no folds, just render until end of line
        render_range(current_offset, line_end(current_line));
      }
    }

    return {current_line, text_line(starting_line, text_content)};
  }

  void set_cursor_line(uint32_t line, bool snap_window) {
    cursor_line = line;
    if (snap_window)
      force_window_cover_cursor();
  }

  void set_window_line(uint32_t line, bool snap_cursor) {
    window_line_start = line;
    window_start_offset = line_start(line);
    if (snap_cursor)
      force_cursor_inside_window();
  }

  void initialize_line_starts() {
    auto text = file.get_text();
    line_starts.push_back(0);
    for (uint32_t offset = 1; offset < text_length(); ++offset) {
      if (text[offset] == '\n' && offset + 1 < text_length())
        line_starts.push_back(offset + 1);
    }
  }

  bool cursor_in_window() {
    return window_line_start <= cursor_line &&
           cursor_line < virtual_window_end();
  }

  uint32_t line_count() const { return line_starts.size(); }
  uint32_t line_start(uint32_t line_number) const {
    return line_starts[line_number - 1];
  }
  uint32_t line_length(uint32_t line_number) const {
    if (line_number == line_starts.size()) {
      return file.get_text().size() - line_start(line_number);
    } else {
      return line_start(line_number + 1) - line_start(line_number);
    }
  }
  uint32_t line_end(uint32_t line_number) const {
    return line_start(line_number) + line_length(line_number) - 1;
  }
  uint32_t text_length() const { return file.get_text().size(); }
  uint32_t window_height, window_width;

  // current location of the cursor
  // note that cursor_column > line_end(cursor_line) is allowed
  // the cursor will just be displayed as if it is at line_end(cursor_line)
  //
  // vim behavior is: if at line end, always move to next line end
  // if not, always show cursor (and navigate) as if it as at line end of
  // current line
  uint32_t cursor_line, cursor_column;

  // the first byte visible in the window.
  // this might note be the first byte in the [window_line_start]th line,
  // e.g. when using word wrap
  uint32_t window_start_offset;

  // the first line visible in the window.
  uint32_t window_line_start;

  input_file::input_file file;

  config::config_settings config;
  // TODO remove this; use the one in the loc map instead
  std::vector<uint32_t> line_starts;
};
