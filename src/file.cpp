module;

#include <memory>
#include <string>

export module file;

import folding;
import org_parser;
import virtual_locations;

namespace input_file {
export class input_file {
public:
  input_file(std::string filename, std::string text_)
      : filename(std::move(filename)), text(std::move(text_)),
        fold_db(std::make_shared<folding::fold_database>(
            folding::parser::parse_org_file(text))),
        loc_map(text, fold_db) {}

  template <typename Self> auto && get_text(this Self &&self) {
    return self.text;
  }

  template <typename Self> auto && get_fold_db(this Self &&self) {
    return self.fold_db;
  }

  template <typename Self> auto && get_loc_map(this Self &&self) {
    return self.loc_map;
  }

  std::string filename;
  std::string text;
  std::shared_ptr<folding::fold_database> fold_db;
  virtual_location::location_map loc_map;

};
} // namespace input_file
