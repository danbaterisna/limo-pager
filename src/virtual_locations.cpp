module;

#include <memory>
#include <optional>
#include <vector>

export module virtual_locations;

import folding;

namespace virtual_location {
export class location_map {
public:
  using offset = uint32_t;

  location_map(const std::string &text,
               std::shared_ptr<folding::fold_database> fold_db)
      : fold_db{std::move(fold_db)} {
    line_starts.push_back(0);
    for (uint32_t offset = 1; offset < text.size(); ++offset) {
      if (text[offset] == '\n' && offset + 1 < text.size()) {
        line_starts.push_back(offset + 1);
      }
    }
  }

  folding::location get_virtual_location(folding::location actual) const {
    return get_virtual_span(actual).first;
  }

  std::pair<folding::location, folding::location> get_virtual_span(folding::location actual) const {
    auto enclosing_fold =
        fold_db->largest_closed_surrounding_fold(actual.byte_offset);
    if (!enclosing_fold.has_value()) {
      return {actual, actual};
    } else {
      auto fold = fold_db->get_fold(*enclosing_fold);
      return {fold.start, fold.end};
    }
  }

  std::optional<uint32_t> get_next_virtual_line(folding::location loc) const {
    auto starting_location = get_virtual_location(loc);
    auto current_location = starting_location;
    while (true) {
      // look for closed folds, which might be obscuring line endings
      auto next_closed_fold_id = fold_db->get_next_closed_fold(current_location.byte_offset);
      if (next_closed_fold_id) {
        // there is a closed fold, check if it's on a different line
        auto fold = fold_db->get_fold(*next_closed_fold_id);
        if (fold.start.line_number != current_location.line_number) {
          auto virtual_end = get_virtual_span(current_location).second.line_number;
          if (virtual_end == line_starts.size()) {
            return std::nullopt;
          } else {
            return get_virtual_location(location_of_line_start(virtual_end + 1)).line_number;
          }
        } else {
          current_location = fold.end;
        }
      } else {
        // no closed fold before this point
        if (current_location.line_number <= line_starts.size()) {
          auto virtual_end = get_virtual_span(current_location).second.line_number;
          if (virtual_end == line_starts.size()) {
            return std::nullopt;
          } else {
            return get_virtual_location(location_of_line_start(virtual_end + 1)).line_number;
          }
        } else {
          return std::nullopt;
        }
      }
    }
    return get_virtual_location(current_location).line_number;
  }

  std::optional<uint32_t> get_prev_virtual_line(folding::location loc) const {
    auto starting_location = get_virtual_location(loc);
    auto current_location = starting_location;
    while (true) {
      // look for closed folds, which might be obscuring line endings
      auto next_closed_fold_id = fold_db->get_prev_closed_fold(current_location.byte_offset);
      if (next_closed_fold_id) {
        // there is a closed fold, check if it's on a different line
        auto fold = fold_db->get_fold(*next_closed_fold_id);
        if (fold.end.line_number != current_location.line_number) {
          if (current_location.line_number == 1) {
            return std::nullopt;
          } else {
            return get_virtual_location(location_of_line_start(current_location.line_number - 1)).line_number;
          }
        } else {
          current_location = fold.start;
        }
      } else {
        // no closed fold before this point
        if (current_location.line_number > 1) {
          if (current_location.line_number == 1) {
            return std::nullopt;
          } else {
            return get_virtual_location(location_of_line_start(current_location.line_number - 1)).line_number;
          }
        } else {
          return std::nullopt;
        }
      }
    }
    return get_virtual_location(current_location).line_number;
  }

private:
  std::shared_ptr<folding::fold_database> fold_db;

  std::vector<uint32_t> line_starts;

  folding::location location_of_line_start(uint32_t line_number) const {
    return folding::location(line_number, line_starts[line_number - 1]);
  }
};
} // namespace virtual_location
