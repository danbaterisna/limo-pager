module;

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <ranges>
#include <string>
#include <vector>

export module text_viewer;
import file;
import virtual_text;
import config;
import folding;

export class text_line {
public:
  uint32_t line_number;
  std::vector<virtual_text> chunks;

  text_line() : line_number{0}, chunks{} {}
  text_line(uint32_t line_number, std::vector<virtual_text> chunks)
      : line_number{line_number}, chunks(std::move(chunks)) {}
};

export class text_viewport {
public:
  // invariant: lines' line_numbers must be sorted in increasing order.
  // format_ranges must be disjoint, and must be ordered from first to last in
  // the text.
  std::vector<text_line> lines;
  bool eof_visible;

  text_viewport() : lines{}, eof_visible(false) {}
  text_viewport(std::vector<text_line> lines, bool eof_visible)
      : lines(std::move(lines)), eof_visible(eof_visible) {}

  style get_character_style(uint32_t line, uint32_t column) {
    return style::Normal;
  }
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
 
  uint32_t cursor_line_number() {
    return cursor_line; 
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

      std::vector<virtual_text> chunks;

      uint32_t current_line = window_line_start;
      uint32_t current_offset =  line_start(window_line_start);
      uint32_t lines_rendered = 0;

      // helper function to render a subrange of text from the file
      auto render_range = [&] (uint32_t start, uint32_t end) {
        // do not strip newlines, that's how the rest of the rendering logic
        // knows to put all chunks after on a new line
        uint32_t substr_length = end - start + 1;
          chunks.emplace_back(
              file.get_text().substr(start, substr_length),
              folding::location(line_number_of_offset(start), start),
              folding::location(line_number_of_offset(end), end));
          current_offset = end + 1;
          if (end >= line_end(current_line)) {
            ++current_line;
            ++lines_rendered;
          }
      };

      while (lines_rendered < window_height && current_line <= line_count()) {
        // generate the next chunk of text
        // if we are at the start of the fold, render the fold itself
        auto enclosing_fold =
            get_fold_db()->largest_closed_surrounding_fold(current_offset);
        if (enclosing_fold.has_value()) {
          // render the fold itself
          auto next_fold = get_fold_db()->get_fold(*enclosing_fold);
          auto fold_start = current_offset;
          auto fold_end = next_fold.end.byte_offset;
          chunks.emplace_back(
            "[...]\n",
            folding::location(line_number_of_offset(fold_start), fold_start),
            folding::location(line_number_of_offset(fold_end), fold_end),
            true,
            style::FoldHighlight
          );
          current_offset = next_fold.end.byte_offset + 1;
          current_line = next_fold.end.line_number;
          if (current_offset > line_end(current_line)) {
            ++current_line;
            ++lines_rendered;
          }
        } else {
          auto next_fold_id = get_fold_db()->get_next_closed_fold(current_offset);
          // if there is a fold on the current line, and we're not there yet, render
          // until the fold
          if (next_fold_id.has_value()) {
            auto next_fold = get_fold_db()->get_fold(*next_fold_id);
            if (next_fold.start.byte_offset > current_offset &&
                next_fold.start.line_number == current_line) {
              render_range(current_offset, next_fold.start.byte_offset - 1);
              continue;
            } 
          }
          // no folds, just render until end of line
          render_range(current_offset, line_end(current_line));
        }
      }
      
      auto wrapped_chunks = apply_word_wrap(chunks, window_width);
      if (wrapped_chunks.size() > window_height) {
        wrapped_chunks.resize(window_height);
      }

      auto text_lines = wrapped_chunks
        | std::views::transform([] (std::vector<virtual_text> chunk) {
            assert(!chunk.empty());
            auto line_number = chunk[0].start.line_number;
            return text_line(line_number, std::move(chunk));
          })
        | std::ranges::to<std::vector<text_line>>();
      bool is_eof_visible = text_lines.size() < window_height && current_line > line_count();
      return text_viewport(text_lines, is_eof_visible);
  }

private:
  
  // Returns the last line visible in the virtual window.
  uint32_t virtual_window_end() const {
    auto rendered = render();
    // take any chunk from the last line, and check its line number
    return rendered.lines.back().chunks[0].start.line_number;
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

  // std::vector<text_line>
  // adjust_for_word_wrap(std::vector<text_line> &lines) const {
  //   // TODO this makes copies of the underlying text because im skill issue.
  //   // we'd need to change first, cut up the lines into pieces that fit in a
  //   // single line
  //   uint32_t actual_screen_width = width_of_text_display(lines);
  //   std::vector<text_line> cut_lines;
  //   for (const text_line &line : lines) {
  //     // special case for zero-sized lines
  //     if (line.text.size() == 0) {
  //       cut_lines.emplace_back(line);
  //       continue;
  //     }
  //     uint32_t current_pos = 0;
  //     while (current_pos < line.text.size()) {
  //       // find where to cut the line. this can be past the end, if it all fits,
  //       // or we need to wrap.
  //       uint32_t current_cut_before = std::min(
  //           (uint32_t)line.text.size(), current_pos + actual_screen_width);
  //       cut_lines.emplace_back(
  //           line.line_number,
  //           std::string(line.text.begin() + current_pos,
  //                       line.text.begin() + current_cut_before));
  //       current_pos = current_cut_before;
  //     }
  //   }
  //   // then, truncate the list to what's visible on the window
  //   if (cut_lines.size() > height_of_text_display()) {
  //     cut_lines.resize(height_of_text_display());
  //   }
  //   return cut_lines;
  // }
  //
  // // returns the line number of the next line after this line is rendered
  // // and the line itself. this does not account for things like word wrap
  // std::pair<uint32_t, std::vector<virtual_text::virtual_text>>
  // render_single_line(uint32_t starting_line) const {
  //   // we need to check if there are any folds on this line, and skip them
  //   // accordingly
  //
  //   std::vector<virtual_text::virtual_text> text;
  //   uint32_t current_line = starting_line,
  //            current_offset = line_start(starting_line);
  //
  //   auto render_range = [&](uint32_t start, uint32_t end) {
  //     uint32_t substr_length = end - start + 1;
  //
  //     // remove any newlines at the end of the string
  //     if (file.get_text()[end] == '\n')
  //       --substr_length;
  //
  //     text_content += file.get_text().substr(start, substr_length);
  //     current_offset = end + 1;
  //     if (end >= line_end(current_line))
  //       ++current_line;
  //   };
  //
  //   while (current_line == starting_line) {
  //     auto next_fold_id = get_fold_db()->get_next_closed_fold(current_offset);
  //     // if there is a fold on the current line, and we're not there yet, render
  //     // until the fold
  //     if (next_fold_id.has_value() &&
  //         get_fold_db()->get_fold(*next_fold_id).start.byte_offset >
  //             current_offset &&
  //         get_fold_db()->get_fold(*next_fold_id).start.line_number == current_line) {
  //       render_range(current_offset,
  //                    get_fold_db()->get_fold(*next_fold_id).start.byte_offset -
  //                        1);
  //       continue;
  //     }
  //     auto enclosing_fold =
  //         get_fold_db()->largest_closed_surrounding_fold(current_offset);
  //     if (enclosing_fold.has_value()) {
  //       // render the fold itself
  //       auto next_fold = get_fold_db()->get_fold(*enclosing_fold);
  //       text_content += "[...]";
  //       current_offset = next_fold.end.byte_offset + 1;
  //       current_line = next_fold.end.line_number;
  //       if (current_offset > line_end(current_line)) {
  //         ++current_line;
  //       }
  //     } else {
  //       // no folds, just render until end of line
  //       render_range(current_offset, line_end(current_line));
  //     }
  //   }
  //
  //   return {current_line, text_line(starting_line, text_content)};
  // }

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
           cursor_line <= virtual_window_end();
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

  uint32_t line_number_of_offset(uint32_t offset) const {
    return std::distance(
      line_starts.begin(),
      upper_bound(line_starts.begin(), line_starts.end(), offset));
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
