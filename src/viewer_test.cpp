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
  EXPECT_THAT(output.lines, ElementsAre(Line(Eq(1), StrEq("line1")),
                                        Line(Eq(2), StrEq("line2")),
                                        Line(Eq(3), StrEq("line3")),
                                        Line(Eq(4), StrEq("line4")),
                                        Line(Eq(5), StrEq("line5"))));
}

TEST(Viewer, MoveWindowDown) {
  text_viewer viewer = sample_viewer(2);
  viewer.move_window_down();
  text_viewport output = viewer.render();

  EXPECT_FALSE(output.eof_visible);
  EXPECT_THAT(output.lines[0].line_number, Eq(2));
  EXPECT_THAT(output.lines[0].text, StrEq("line2"));
  EXPECT_THAT(output.lines[1].line_number, Eq(3));
  EXPECT_THAT(output.lines[1].text, StrEq("line3"));
}

TEST(Viewer, MoveCursorDown) {
  text_viewer viewer = sample_viewer(2);
  viewer.move_cursor_down();
  viewer.move_cursor_down();
  viewer.move_cursor_down();
  text_viewport output = viewer.render();

  EXPECT_FALSE(output.eof_visible);
  EXPECT_THAT(output.cursor_line, Eq(4));
  EXPECT_THAT(output.lines, ElementsAre(Line(Eq(3), StrEq("line3")),
                                        Line(Eq(4), StrEq("line4"))));
}

text_viewer sample_viewer_2(uint32_t height, uint32_t width) {
  auto input_file = input_file::input_file("test_file",  "line1line1line1\nline2line2line2\n");
  return text_viewer(height, width, input_file);
}

TEST(Viewer, Folding) {
  text_viewer viewer = sample_viewer_2(10, 6);
  text_viewport output = viewer.render();
  // ASSERT_THAT(output.lines.size(), 6);
  EXPECT_THAT(output.lines[0].line_number, Eq(1));
  EXPECT_THAT(output.lines[0].text, StrEq("line1"));
  EXPECT_THAT(output.lines[0], Line(Eq(1), StrEq("line1")));
  EXPECT_THAT(output.lines[1], Line(Eq(1), StrEq("line1")));
  EXPECT_THAT(output.lines[2], Line(Eq(1), StrEq("line1")));
  EXPECT_THAT(output.lines[3], Line(Eq(2), StrEq("line2")));
  EXPECT_THAT(output.lines[4], Line(Eq(2), StrEq("line2")));
  EXPECT_THAT(output.lines[5], Line(Eq(2), StrEq("line2")));
}
