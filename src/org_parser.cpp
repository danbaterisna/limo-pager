module;

#include <cstdint>
#include <ranges>
#include <string>
#include <vector>
#include <iostream>

export module org_parser;
import folding;

namespace folding {
namespace parser {

using line_ranges = std::vector<std::pair<location, location>>;

line_ranges find_line_ranges(const std::string &file_contents) {
  std::vector<std::pair<location, location>> line_ranges;
  uint32_t current_line = 1;
  location current_line_start{1, 0};

  for (uint32_t byte_offset = 0; byte_offset <= file_contents.size();
       ++byte_offset) {

    if (byte_offset < file_contents.size() &&
            file_contents[byte_offset] == '\n' ||
        // if the file doesn't end in a newline, we still want to process the
        // last line
        byte_offset == file_contents.size() &&
            file_contents[byte_offset - 1] != '\n') {
      location current_location{current_line, byte_offset};
      // new line detected
      // TODO does this work on windows? probably, /n still terminates the line
      // even if the line ending is /r/n ...

      line_ranges.emplace_back(current_line_start, current_location);

      current_line++;
      current_line_start = location{current_line, byte_offset + 1};
    }
  }

  return line_ranges;
}

template <std::ranges::range R> uint32_t indent_of_range(R &&range) {
  auto prefix = range | std::views::take_while([](char c) { return c == '*'; });
  return std::ranges::distance(prefix);
}

export fold_set parse_org_file(const std::string &file_contents) {

  line_ranges markers = find_line_ranges(file_contents);

  // TODO this would be clearer as a stack...
  // pair of {location of header, indent level of header}
  std::vector<std::pair<location, uint32_t>> open_folds;
  fold_set final_set;

  for (const auto &[line_start, line_end] : markers) {
    uint32_t indent_level = indent_of_range(
        std::string_view(file_contents)
            .substr(line_start.byte_offset,
                    line_end.byte_offset - line_start.byte_offset + 1));

    // not a header
    if (indent_level == 0)
      continue;

    // pop off all the preceding unclosed headers
    // with an indent level >= this one
    while (!open_folds.empty() && open_folds.back().second >= indent_level) {
      auto fold_start = open_folds.back().first;
      auto before_line_start =
          location{line_start.line_number - 1, line_start.byte_offset - 1};
      open_folds.pop_back();
      final_set.emplace_back(fold_start, before_line_start);
    }

    auto after_line_end =
        location{line_end.line_number + 1, line_end.byte_offset + 1};
    open_folds.emplace_back(after_line_end, indent_level);
  }

  // pop off all remaining folds
  location file_end = markers.back().second;

  while (!open_folds.empty()) {
    final_set.emplace_back(open_folds.back().first, file_end);
    open_folds.pop_back();
  }

  // filter out empty folds
  final_set = final_set | std::views::filter([](const fold &f) {
                return f.start.byte_offset <= f.end.byte_offset;
              }) |
              std::ranges::to<fold_set>();

  return final_set;
}

} // namespace parser
} // namespace folding
