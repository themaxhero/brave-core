/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/split_view/split_view_grid.h"

#include "base/check.h"
#include "base/check_op.h"
#include "brave/grit/brave_generated_resources.h"
#include "chrome/grit/generated_resources.h"
#include "components/split_tabs/split_tab_visual_data.h"

namespace split_view {

bool IsGridSplit(size_t tab_count) {
  return tab_count > 2u && tab_count <= split_tabs::kMaxTabsInSplit;
}

GridCell GetGridCell(split_tabs::SplitTabLayout layout,
                     size_t tab_count,
                     size_t index) {
  CHECK(IsGridSplit(tab_count));
  CHECK_LT(index, tab_count);

  // The first two tabs share the first line (row when side by side, column
  // when stacked), and the others share the second line. A tab alone on its
  // line spans it.
  const int line = index < 2u ? 0 : 1;
  const int position = static_cast<int>(index % 2u);
  const int span = (line == 1 && tab_count == 3u) ? 2 : 1;

  GridCell cell;
  if (layout == split_tabs::SplitTabLayout::kSideBySide) {
    cell.row = line;
    cell.column = position;
    cell.column_span = span;
  } else {
    cell.column = line;
    cell.row = position;
    cell.row_span = span;
  }
  return cell;
}

std::optional<int> GetAccessibleTabLabelFormatStringForGrid(
    split_tabs::SplitTabLayout layout,
    size_t tab_count,
    size_t index) {
  if (!IsGridSplit(tab_count) || index >= tab_count) {
    return std::nullopt;
  }

  const GridCell cell = GetGridCell(layout, tab_count, index);
  if (cell.column_span == 2) {
    return cell.row == 0 ? IDS_TAB_AX_LABEL_SPLIT_TAB_TOP_VIEW_FORMAT
                         : IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_VIEW_FORMAT;
  }
  if (cell.row_span == 2) {
    return cell.column == 0 ? IDS_TAB_AX_LABEL_SPLIT_TAB_LEFT_VIEW_FORMAT
                            : IDS_TAB_AX_LABEL_SPLIT_TAB_RIGHT_VIEW_FORMAT;
  }
  if (cell.row == 0) {
    return cell.column == 0 ? IDS_TAB_AX_LABEL_SPLIT_TAB_TOP_LEFT_VIEW_FORMAT
                            : IDS_TAB_AX_LABEL_SPLIT_TAB_TOP_RIGHT_VIEW_FORMAT;
  }
  return cell.column == 0 ? IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_LEFT_VIEW_FORMAT
                          : IDS_TAB_AX_LABEL_SPLIT_TAB_BOTTOM_RIGHT_VIEW_FORMAT;
}

}  // namespace split_view
