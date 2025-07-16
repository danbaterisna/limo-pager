module;

#include <optional>
#include <cstdint>
#include <vector>
#include <map>

export module folding;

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

export class fold_database {
public:

  // handles for fold. can only be created inside a fold_database
  class id {
    uint32_t v;
    id(uint32_t v) : v{v} {}
    friend fold_database;
  };

  using offset = uint32_t;
  bool is_open(id fold_id) { return true; }
  fold get_fold(id fold_id) {
    return folds[fold_id.v];
 }
  void close_fold(id fold_id) {
    fold_state[fold_id] = false;
  }
  void open_fold (id fold_id) {
    fold_state[fold_id] = true;
  }

  std::optional<id> get_next_fold(offset offset) {
    auto next_fold = folds_by_start_offset.lower_bound(offset);
    if (next_fold == folds_by_start_offset.end()) {
      return std::nullopt;
    } else {
      return next_fold->second;
    }
  }

private:

  fold_set folds;
  std::map<id, bool> fold_state;
  std::map<offset, id> folds_by_start_offset;
};
