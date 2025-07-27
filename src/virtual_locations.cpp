module;

#include <memory>
#include <vector>
#include <optional>

export module virtual_locations;

import folding;

namespace virtual_location {
export class location_map {
public:
  using offset = uint32_t;

  location_map(const std::string &text, std::shared_ptr<folding::fold_database> fold_db) :
    fold_db{std::move(fold_db)} {
    line_starts.push_back(0);
    for (uint32_t offset = 1; offset < text.size(); ++offset) {
      if (text[offset] == '\n' && offset + 1 < text.size())
        line_starts.push_back(offset + 1);
    }
  }

  folding::location get_virtual_location(folding::location actual) {
    auto enclosing_fold = fold_db->largest_closed_surrounding_fold(actual.byte_offset);
    if (!enclosing_fold.has_value()) {
      return actual;
    } else {
      return fold_db->get_fold(*enclosing_fold).start;
    }
  }

  std::optional<uint32_t> get_next_virtual_line(folding::location loc) {
    auto enclosing_fold = fold_db->largest_closed_surrounding_fold(loc.byte_offset);
    uint32_t result;
    if (!enclosing_fold.has_value()) {
      result = loc.line_number + 1;
    } else {
      result = fold_db->get_fold(*enclosing_fold).end.line_number + 1;
    }
    return (result <= line_starts.size() ? std::optional(result) : std::nullopt);
  }

  std::optional<uint32_t> get_prev_virtual_line(folding::location loc) {
    auto enclosing_fold = fold_db->largest_closed_surrounding_fold(loc.byte_offset);
    uint32_t result;
    if (!enclosing_fold.has_value()) {
      result = loc.line_number - 1;
    } else {
      result = fold_db->get_fold(*enclosing_fold).start.line_number - 1;
    }
    return (result > 0 ? std::optional(result) : std::nullopt);
  }

private:
  std::shared_ptr<folding::fold_database> fold_db;

  std::vector<uint32_t> line_starts;
};
} // namespace locations
