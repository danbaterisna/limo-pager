module;

#include <cassert>
#include <cstdint>
#include <string>
#include <vector>

export module text_viewer;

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
public:
  text_viewer(uint32_t height, uint32_t width, std::string text)
      : window_height(height), window_width(width), window_start_offset(0),
        window_line_start(1), cursor_line(1), cursor_column(1),
        text(std::move(text)) {

    initialize_line_starts();
  }

  // move the window up by one text line
  void move_window_up() {
    if (window_line_start > 1) {
      window_line_start--;
      window_start_offset = line_start(window_line_start);
      if (!cursor_in_window())
        move_cursor_up();
    }
  }

  // move the cursor up by one text line
  void move_cursor_up() {
    if (cursor_line > 1) {
      cursor_line--;
      window_start_offset = line_start(window_line_start);
      if (!cursor_in_window())
        move_cursor_up();
    }
  }

  // move the window down by one text line
  void move_window_down() {
    if (window_line_start < line_count()) {
      window_line_start++;
      window_start_offset = line_start(window_line_start);
      if (!cursor_in_window())
        move_cursor_down();
    }
  }

  void move_cursor_down() {
    if (cursor_line < line_count()) {
      cursor_line++;
      if (!cursor_in_window())
        move_cursor_down();
    }
  }

  // Returns the list of lines visible at the current start point.
  text_viewport render() const {
    std::vector<text_line> lines;
    for (uint32_t line_to_render = window_line_start;
         line_to_render <= line_count() &&
         line_to_render - window_line_start < window_height;
         ++line_to_render) {
      uint32_t render_start =
          std::max(window_start_offset, line_start(line_to_render));
      uint32_t render_end = line_to_render == line_count()
                                ? text_length()
                                : line_start(line_to_render + 1);
      lines.emplace_back(line_to_render,
                         text.substr(render_start, render_end - render_start));
    }
    return text_viewport(lines,
                         window_line_start + window_height > line_count(),
                         cursor_line, cursor_column);
  }

private:
  void initialize_line_starts() {
    line_starts.push_back(0);
    for (uint32_t offset = 1; offset < text_length(); ++offset) {
      if (text[offset] == '\n' && offset + 1 < text_length())
        line_starts.push_back(offset + 1);
    }
  }

  bool cursor_in_window() {
    return cursor_line >= window_line_start &&
           cursor_line < window_line_start + window_height;
  }

  uint32_t line_count() const { return line_starts.size(); }
  uint32_t line_start(uint32_t line_number) const {
    return line_starts[line_number - 1];
  }
  uint32_t line_length(uint32_t line_number) const {
    if (line_number == line_starts.size()) {
      return text.size() - line_start(line_number);
    } else {
      return line_start(line_number) - line_start(line_number + 1);
    }
  }
  uint32_t text_length() const { return text.size(); }
  uint32_t window_height, window_width;

  // current location of the cursor
  uint32_t cursor_line, cursor_column;

  // the first byte visible in the window.
  // this might note be the first byte in the [window_line_start]th line,
  // e.g. when using word wrap
  uint32_t window_start_offset;

  // the first line visible in the window.
  uint32_t window_line_start;

  std::string text;
  std::vector<uint32_t> line_starts;
};
