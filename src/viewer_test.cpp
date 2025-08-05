#include "gmock/gmock.h"

using ::testing::DescribeMatcher;
using ::testing::ElementsAre;
using ::testing::Eq;
using ::testing::ExplainMatchResult;
using ::testing::StrEq;

import text_viewer;
import folding;
import file;

MATCHER_P2(Line, line_no, text,
           "is line that " + DescribeMatcher<uint32_t>(line_no, negation) +
               +(negation ? " or" : " with") + " text that " +
               DescribeMatcher<std::string>(text, negation)) {
  return ExplainMatchResult(line_no, arg.line_number, result_listener) &&
         ExplainMatchResult(text, arg.text, result_listener);
}

text_viewer sample_viewer(uint32_t height) {
  auto input_file = input_file::input_file("test_file",  "line1\nline2\nline3\nline4\nline5\nline6\n");
  return text_viewer(height, 20, input_file);
}


TEST(Viewer, InitialState) {
  text_viewer viewer = sample_viewer(5);
  text_viewport output = viewer.render();

  EXPECT_FALSE(output.eof_visible);
  EXPECT_THAT(output.lines, ElementsAre(Line(Eq(1), StrEq("line1\n")),
                                        Line(Eq(2), StrEq("line2\n")),
                                        Line(Eq(3), StrEq("line3\n")),
                                        Line(Eq(4), StrEq("line4\n")),
                                        Line(Eq(5), StrEq("line5\n"))));
}

TEST(Viewer, MoveWindowDown) {
  text_viewer viewer = sample_viewer(2);
  viewer.move_window_down();
  text_viewport output = viewer.render();

  EXPECT_FALSE(output.eof_visible);
  EXPECT_THAT(output.lines, ElementsAre(Line(Eq(2), StrEq("line2\n")),
                                        Line(Eq(3), StrEq("line3\n"))));
}

TEST(Viewer, MoveCursorDown) {
  text_viewer viewer = sample_viewer(2);
  viewer.move_cursor_down();
  viewer.move_cursor_down();
  viewer.move_cursor_down();
  text_viewport output = viewer.render();

  EXPECT_FALSE(output.eof_visible);
  EXPECT_THAT(output.cursor_line, Eq(4));
  EXPECT_THAT(output.lines, ElementsAre(Line(Eq(3), StrEq("line3\n")),
                                        Line(Eq(4), StrEq("line4\n"))));
}
