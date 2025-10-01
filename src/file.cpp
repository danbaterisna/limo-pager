module;

#include <memory>
#include <string>
#include <functional>

export module file;

import folding;
import org_parser;
import virtual_locations;

namespace input_file {

folding::fold_provider default_provider(const std::string &filename) {
  return folding::fold_provider{folding::parser::parse_org_file};
}

export class input_file {
public:
  input_file(std::string filename, std::string text_, const folding::fold_provider &fp)
      : filename(std::move(filename)), text(std::move(text_)),
        fold_db(std::make_shared<folding::fold_database>(fp(text))),
        loc_map(text, fold_db) {}

  input_file(std::string filename, std::string text_)
      : filename(std::move(filename)), text(std::move(text_)),
        fold_db(std::make_shared<folding::fold_database>(default_provider(filename)(text))),
        loc_map(text, fold_db) {}

  template <typename Self> auto &&get_text(this Self &&self) {
    return self.text;
  }

  template <typename Self> auto &&get_fold_db(this Self &&self) {
    return self.fold_db;
  }

  template <typename Self> auto &&get_loc_map(this Self &&self) {
    return self.loc_map;
  }

  std::string filename;
  std::string text;
  std::shared_ptr<folding::fold_database> fold_db;
  virtual_location::location_map loc_map;
};
} // namespace input_file
