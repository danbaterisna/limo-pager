module;

#include <cstdint>
#include <functional>
#include <map>
#include <set>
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

export using fold_provider = std::function<fold_set(const std::string &)>;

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
      folds_by_start_offset.emplace(fold.start.byte_offset, id(idx, id_key{}));
      close_fold(id(idx, id_key{}));
    }
  }

  // handles for fold. the id_key constructor parameter ensures
  // it can only be created inside a fold_database
  class id {
    uint32_t v;
    id(uint32_t v, id_key) : v{v} {}
    friend fold_database;

  public:
    auto operator<=>(const id &) const = default;
  };

  using offset = uint32_t;
  bool is_open(id fold_id) const { return fold_state.at(fold_id); }
  fold get_fold(id fold_id) const { return folds[fold_id.v]; }
  void close_fold(id fold_id) { 
    fold_state[fold_id] = false;
    closed_fold_starts.insert(get_fold(fold_id).start.byte_offset);
    clear_largest_closed_cache();
  }
  void open_fold(id fold_id) { 
    fold_state[fold_id] = true;
    closed_fold_starts.erase(get_fold(fold_id).start.byte_offset);
    clear_largest_closed_cache();
  }
  void toggle_fold(id fold_id) {
    if (fold_state[fold_id]) {
      close_fold(fold_id);
    } else {
      open_fold(fold_id);
    }
    clear_largest_closed_cache();
  }

  std::optional<id> largest_closed_surrounding_fold(offset offset) const {
    if (largest_closed_cache.contains(offset)) {
      return largest_closed_cache.at(offset);
    }
    std::optional<id> ans{std::nullopt};
    for (const auto &[fold_start, fold_id] : folds_by_start_offset) {
      auto fold = get_fold(fold_id);
      if (fold_start <= offset && offset <= fold.end.byte_offset &&
          !is_open(fold_id)) {
        if (!ans.has_value() ||
            fold.start.byte_offset < get_fold(*ans).start.byte_offset) {
          ans = fold_id;
        }
      }
    }
    largest_closed_cache.insert(std::pair{offset, ans});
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

  std::optional<id> get_prev_fold(offset offset) const {
    auto next_fold = folds_by_start_offset.upper_bound(offset);
    if (next_fold == folds_by_start_offset.begin()) {
      return std::nullopt;
    } else {
      return prev(next_fold, 1)->second;
    }
  }

  std::optional<id> get_next_closed_fold(offset offset) const {
    auto next_fold = closed_fold_starts.upper_bound(offset);
    if (next_fold == closed_fold_starts.end()) {
      return std::nullopt;
    } else {
      return folds_by_start_offset.at(*next_fold);
    }
  }

  std::optional<id> get_prev_closed_fold(offset offset) const {
    auto prev_fold = closed_fold_starts.lower_bound(offset);
    if (prev_fold == closed_fold_starts.begin()) {
      return std::nullopt;
    } else {
      return folds_by_start_offset.at(*prev(prev_fold, 1));
    }
    
  }

private:
  fold_set folds;
  std::map<id, bool> fold_state;
  std::map<offset, id> folds_by_start_offset;
  std::set<offset> closed_fold_starts;

  mutable std::map<offset, std::optional<id>> largest_closed_cache;

  void clear_largest_closed_cache() {
    largest_closed_cache.clear();
  }
};

} // namespace folding
