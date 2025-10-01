#include "gmock/gmock.h"
#include <memory>

import folding;
import virtual_locations;

using ::testing::Eq;
using ::testing::IsTrue;
using ::testing::IsFalse;
using ::testing::StrEq;

TEST(LocationMap, VirtualMap) {
  using namespace folding;

  auto fold_db = std::make_shared<fold_database>(
      fold_set{fold(location(2, 6), location(3, 17)),
               fold(location(4, 18), location(4, 18))});
  virtual_location::location_map locmap("line1\nline2\nline3\n\nline4\n",
                                        fold_db);

  auto loc1 = locmap.get_virtual_location(location(2, 6));
  EXPECT_THAT(loc1.line_number, Eq(2));
  EXPECT_THAT(loc1.byte_offset, Eq(6));

  auto loc2 = locmap.get_virtual_location(location(3, 12));
  EXPECT_THAT(loc2.line_number, Eq(2));
  EXPECT_THAT(loc2.byte_offset, Eq(6));

  auto loc3 = locmap.get_virtual_location(location(4, 18));
  EXPECT_THAT(loc3.line_number, Eq(4));
  EXPECT_THAT(loc3.byte_offset, Eq(18));

  auto loc4 = locmap.get_virtual_location(location(5, 19));
  EXPECT_THAT(loc4.line_number, Eq(5));
  EXPECT_THAT(loc4.byte_offset, Eq(19));

}

TEST(LocationMap, Navigation) {
  using namespace folding;

  auto fold_db = std::make_shared<fold_database>(
      fold_set{fold(location(2, 6), location(3, 17)),
               fold(location(4, 18), location(4, 18))});
  virtual_location::location_map locmap("line1\nline2\nline3\n\nline4\n",
                                        fold_db);

  auto loc1 = locmap.get_next_virtual_line(location(1, 0));
  ASSERT_THAT(loc1, IsTrue());
  EXPECT_THAT(*loc1, 2);

  auto loc2 = locmap.get_next_virtual_line(location(2, 6));
  ASSERT_THAT(loc2, IsTrue());
  EXPECT_THAT(*loc2, 4);

  auto loc3 = locmap.get_next_virtual_line(location(3, 12));
  ASSERT_THAT(loc2, IsTrue());
  EXPECT_THAT(*loc2, 4);
  //
  // auto loc4 = locmap.get_next_virtual_line(location(4, 18));
  // ASSERT_THAT(loc4, IsTrue());
  // EXPECT_THAT(*loc4, 5);

  auto loc5 = locmap.get_next_virtual_line(location(5, 19));
  EXPECT_THAT(loc5, IsFalse());

  auto loc6 = locmap.get_prev_virtual_line(location(5, 19));
  EXPECT_THAT(loc6, IsTrue());
  ASSERT_THAT(*loc6, 4);

  auto loc7 = locmap.get_prev_virtual_line(location(4, 18));
  EXPECT_THAT(loc7, IsTrue());
  ASSERT_THAT(*loc7, 2);
}

