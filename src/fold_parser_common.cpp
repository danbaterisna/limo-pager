module;

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

export module fold_parser_common;

namespace parser {

export struct location {
  uint32_t line_number, byte_offset;
  location(uint32_t line_number, uint32_t byte_offset) : line_number{line_number}, byte_offset{byte_offset} {}
};

export struct fold {
  location start, end;
  fold(location start, location end) : start{start}, end{end} {}
};

export using fold_set = std::vector<fold>;

using fold_parser = std::function<fold_set(std::string)>;

}
