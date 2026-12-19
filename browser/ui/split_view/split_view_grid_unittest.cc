/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/split_view/split_view_grid.h"

#include "brave/grit/brave_generated_resources.h"
#include "chrome/grit/generated_resources.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace split_view {

using split_tabs::SplitTabLayout;

TEST(SplitViewGridTest, IsGridSplit) {
  EXPECT_FALSE(IsGridSplit(1u));
  EXPECT_FALSE(IsGridSplit(2u));
  EXPECT_TRUE(IsGridSplit(3u));
  EXPECT_TRUE(IsGridSplit(4u));
  EXPECT_FALSE(IsGridSplit(5u));
}

TEST(SplitViewGridTest, SideBySideCells) {
  constexpr SplitTabLayout kLayout = SplitTabLayout::kSideBySide;
  EXPECT_EQ(GetGridCell(kLayout, 4u, 0u), (GridCell{0, 0, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 1u), (GridCell{1, 0, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 2u), (GridCell{0, 1, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 3u), (GridCell{1, 1, 1, 1}));

  // The third tab of a three-tab split spans the bottom row.
  EXPECT_EQ(GetGridCell(kLayout, 3u, 2u), (GridCell{0, 1, 2, 1}));
}

TEST(SplitViewGridTest, StackedCells) {
  constexpr SplitTabLayout kLayout = SplitTabLayout::kStacked;
  EXPECT_EQ(GetGridCell(kLayout, 4u, 0u), (GridCell{0, 0, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 1u), (GridCell{0, 1, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 2u), (GridCell{1, 0, 1, 1}));
  EXPECT_EQ(GetGridCell(kLayout, 4u, 3u), (GridCell{1, 1, 1, 1}));

  // The third tab of a three-tab split spans the right column.
  EXPECT_EQ(GetGridCell(kLayout, 3u, 2u), (GridCell{1, 0, 1, 2}));
}

TEST(SplitViewGridTest, AccessibleLabels) {
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(
                SplitTabLayout::kSideBySide, 2u, 0u),
            std::nullopt);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(
                SplitTabLayout::kSideBySide, 4u, 4u),
            std::nullopt);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(
                SplitTabLayout::kSideBySide, 4u, 1u),
            IDS_TAB_AX_LABEL_SPLIT_TAB_TOP_RIGHT_VIEW_FORMAT);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(
                SplitTabLayout::kSideBySide, 4u, 2u),
            IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_LEFT_VIEW_FORMAT);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(
                SplitTabLayout::kSideBySide, 3u, 2u),
            IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_VIEW_FORMAT);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(SplitTabLayout::kStacked,
                                                     3u, 2u),
            IDS_TAB_AX_LABEL_SPLIT_TAB_RIGHT_VIEW_FORMAT);
  EXPECT_EQ(GetAccessibleTabLabelFormatStringForGrid(SplitTabLayout::kStacked,
                                                     4u, 3u),
            IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_RIGHT_VIEW_FORMAT);
}

}  // namespace split_view
