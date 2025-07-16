#include "gmock/gmock.h"

import fold_parser_common;
import org_parser;

using namespace parser;

using ::testing::UnorderedElementsAre;
using ::testing::Eq;
using ::testing::DescribeMatcher;
using ::testing::ExplainMatchResult;

MATCHER_P2(Location, line_no, byte_offset,
    "is located at line that " + DescribeMatcher<uint32_t>(line_no, negation) +
    (negation ? " or" : " and") + " offset that " + DescribeMatcher<uint32_t>(byte_offset, negation)) {
  return ExplainMatchResult(line_no, arg.line_number, result_listener) &&
    ExplainMatchResult(byte_offset, arg.byte_offset, result_listener);
}

MATCHER_P2(Fold, start, end,
    "is fold whose start " + DescribeMatcher<location>(start, negation) +
    (negation ? " or" : " and") + " whose end " + DescribeMatcher<location>(end, negation)) {
  return ExplainMatchResult(start, arg.start, result_listener) &&
    ExplainMatchResult(end, arg.end, result_listener);
}

TEST(OrgParser, ParseFile0) {
  std::string file_contents = "* header 1\n"
    "content\n"
    "content\n";

  parser::fold_set folds = parser::parse_org_file(file_contents);

  EXPECT_THAT(folds[0].start, Location(Eq(2), Eq(11)));
  EXPECT_THAT(folds[0].end, Location(Eq(3), Eq(26)));
}

TEST(OrgParser, ParseFile1) {
  std::string file_contents = "* header 1\n"
    "content\n"
    "content\n"
    "* header 2\n"
    "content\n"
    "**subheader 1\n"
    "content\n"
    "* header 3\n"
    "** subheader 2\n";

  parser::fold_set folds = parser::parse_org_file(file_contents);

  EXPECT_THAT(folds,
      UnorderedElementsAre(
        Fold(Location(Eq(2), Eq(11)), Location(Eq(3), Eq(26))),
        Fold(Location(Eq(5), Eq(38)), Location(Eq(7), Eq(67))),
        Fold(Location(Eq(7), Eq(60)), Location(Eq(7), Eq(67))),
        Fold(Location(Eq(9), Eq(79)), Location(Eq(9), Eq(93)))));
  // EXPECT_THAT(folds[0].start, Location(Eq(2), Eq(11)));
  // EXPECT_THAT(folds[0].end, Location(Eq(3), Eq(26)));
  // EXPECT_THAT(folds[1].start, Location(Eq(5), Eq(38)));
  // EXPECT_THAT(folds[1].end, Location(Eq(7), Eq(67)));
  // TODO check the other start/end points
}

