module;

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <ranges>
#include <set>
#include <vector>

export module folding;

namespace folding {

export struct location {
  uint32_t line_number, byte_offset;
  location(uint32_t line_number, uint32_t byte_offset)
      : line_number{line_number}, byte_offset{byte_offset} {}

  auto operator<=> (const location &other) {
    return byte_offset <=> other.byte_offset;
  }
};

export struct fold {
  location start, end;
  fold(location start, location end) : start{start}, end{end} {}
  uint32_t length() { return end.byte_offset - start.byte_offset; }
  bool contains(uint32_t off) {
    return start.byte_offset <= off && off <= end.byte_offset;
  }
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
    find_fold_parents();
  }

  // handles for fold. the id_key constructor parameter ensures
  // it can only be created inside a fold_database
  // to future me rewriting this in rust use a lifetime constraint for this ty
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
    for (auto current = enclosing_fold(offset); current.has_value();
         current = fold_parent(*current)) {
      if (!is_open(*current)) {

        ans = current;
      }
    }
    return ans;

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

  /// Find the next closed fold after or including a given offset.
  std::optional<id> get_next_closed_fold(offset offset) const {
    auto next_fold = closed_fold_starts.upper_bound(offset);
    if (next_fold == closed_fold_starts.end()) {
      return std::nullopt;
    } else {
      auto fold = folds_by_start_offset.at(*next_fold);
      return largest_closed_surrounding_fold(get_fold(fold).start.byte_offset);
    }
  }

  /// Find the previous closed fold before or including a given offset.
  std::optional<id> get_prev_closed_fold(offset offset) const {
    auto prev_fold = closed_fold_starts.lower_bound(offset);
    if (prev_fold == closed_fold_starts.begin()) {
      return std::nullopt;
    } else {
      auto fold = folds_by_start_offset.at(*prev(prev_fold, 1));
      return largest_closed_surrounding_fold(get_fold(fold).start.byte_offset);
    }
  }

private:
  fold_set folds;
  std::map<id, bool> fold_state;
  std::map<offset, id> folds_by_start_offset;
  std::set<offset> closed_fold_starts;
  // map with the property that if an offset is surrounded by a fold,
  // that fold must be _enclosing_fold.upper_bound(offset)
  std::map<offset, id> _enclosing_fold;
  // smallest enclosing fold of a given fold
  std::map<id, id> _fold_parent;

  mutable std::map<offset, std::optional<id>> largest_closed_cache;

  void clear_largest_closed_cache() { largest_closed_cache.clear(); }

  std::optional<id> fold_parent(id fold_id) const {
    auto it = _fold_parent.find(fold_id);
    if (it == _fold_parent.end()) {
      return std::nullopt;
    } else {
      return it->second;
    }
  }

  std::optional<id> enclosing_fold(offset off) const {
    auto it = _enclosing_fold.upper_bound(off);
    if (it == _enclosing_fold.end() || !get_fold(it->second).contains(off)) {
      return std::nullopt;
    } else {
      return it->second;
    }
  }

  void find_fold_parents() {
    // use a standard sweep line algorithm to assign each fold's parent
    using namespace std::ranges;
    using fold_event = std::tuple<uint32_t, id, bool>;
    // vector of {offset, fold id, is this a fold open}
    std::vector<fold_event> linearized_endpoints =
        folds | views::enumerate |
        views::transform([](std::tuple<uint32_t, fold> idx_f) {
          auto [idx, f] = idx_f;
          return std::vector{
              std::tuple{f.start.byte_offset, id(idx, id_key{}), true},
              {f.end.byte_offset, id(idx, id_key{}), false}};
        }) |
        views::join | to<std::vector<std::tuple<uint32_t, id, bool>>>();
    sort(linearized_endpoints, [this](fold_event a, fold_event b) {
      auto &[a_offset, a_id, a_is_open] = a;
      auto &[b_offset, b_id, b_is_open] = b;
      if (a_offset != b_offset)
        return a_offset < b_offset;
      else if (a_is_open != b_is_open)
        // we want to process opens before closes
        return a_is_open > b_is_open;
      else
        // we want to process the shorter fold first
        return get_fold(a_id).length() < get_fold(b_id).length();
    });

    std::vector<id> open_folds;
    for (auto [offset, fold_id, is_open] : linearized_endpoints) {
      if (is_open) {
        if (!open_folds.empty()) {
          _fold_parent.emplace(fold_id, open_folds.back());
          _enclosing_fold.emplace(offset, open_folds.back());
        }
        open_folds.push_back(fold_id);
      } else {
        assert(!open_folds.empty() && open_folds.back() == fold_id);
        _enclosing_fold.emplace(offset + 1, fold_id);
        open_folds.pop_back();
      }
    }
  }
};

} // namespace folding
