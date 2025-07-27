module;

#include <cstdint>
#include <map>
#include <optional>
#include <ranges>
#include <vector>

export module folding;

namespace folding {

export struct location {
  uint32_t line_number, byte_offset;
  location(uint32_t line_number, uint32_t byte_offset)
      : line_number{line_number}, byte_offset{byte_offset} {}
};

export struct fold {
  location start, end;
  fold(location start, location end) : start{start}, end{end} {}
};

export using fold_set = std::vector<fold>;

// this whole DB can be optimized
export class fold_database {
  class id_key {
    friend fold_database;
    id_key() {}
  };

public:
  fold_database() = default;
  fold_database(fold_set folds_) : folds(std::move(folds_)) {
    for (const auto &[idx, fold] : folds | std::views::enumerate) {
      fold_state[id(idx, id_key{})] = false;
      folds_by_start_offset.emplace(fold.start.byte_offset, id(idx, id_key{}));
    }
  }

  // handles for fold. the id_key constructor parameter ensures
  // it can only be created inside a fold_database
  struct id {
    uint32_t v;
    id(uint32_t v, id_key) : v{v} {}
    friend fold_database;
    auto operator<=>(const id &) const = default;
  };

  using offset = uint32_t;
  bool is_open(id fold_id) const { return fold_state.at(fold_id); }
  fold get_fold(id fold_id) const { return folds[fold_id.v]; }
  void close_fold(id fold_id) { fold_state[fold_id] = false; }
  void open_fold(id fold_id) { fold_state[fold_id] = true; }
  void toggle_fold(id fold_id) { fold_state[fold_id] = !fold_state[fold_id]; }

  std::optional<id> largest_closed_surrounding_fold(offset offset) const {
    std::optional<id> ans{std::nullopt};
    for (const auto &[fold_start, fold_id] : folds_by_start_offset) {
      auto fold = get_fold(fold_id);
      if (fold_start <= offset && offset <= fold.end.byte_offset && !is_open(fold_id)) {
        if (!ans.has_value() || fold.start.byte_offset < get_fold(*ans).start.byte_offset) {
          ans = fold_id;
        }
      }
    }
    return ans;
  }

  std::optional<id> get_next_fold(offset offset) const {
    auto next_fold = folds_by_start_offset.lower_bound(offset);
    if (next_fold == folds_by_start_offset.end()) {
      return std::nullopt;
    } else {
      return next_fold->second;
    }
  }

  std::optional<id> get_next_closed_fold(offset offset) const {
    auto next_fold = folds_by_start_offset.lower_bound(offset);
    if (next_fold == folds_by_start_offset.end()) {
      return std::nullopt;
    } else {
      auto possible_next = next_fold->second;
      if (!is_open(possible_next)) {
        return possible_next;
      } else {
        return get_next_closed_fold(get_fold(possible_next).start.byte_offset +
                                    1);
      }
    }
  }

private:
  fold_set folds;
  std::map<id, bool> fold_state;
  std::map<offset, id> folds_by_start_offset;
};

} // namespace folding
