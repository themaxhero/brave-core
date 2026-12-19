/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_SPLIT_VIEW_SPLIT_VIEW_GRID_H_
#define BRAVE_BROWSER_UI_SPLIT_VIEW_SPLIT_VIEW_GRID_H_

#include <cstddef>
#include <optional>

namespace split_tabs {
enum class SplitTabLayout;
}  // namespace split_tabs

// A split of more than two tabs (up to split_tabs::kMaxTabsInSplit) is laid out
// as a 2x2 grid:
//
//   Side by side (rows first)        Stacked (columns first)
//   +-------+-------+                +-------+-------+
//   |   0   |   1   |                |   0   |   2   |
//   +-------+-------+                +-------+       |
//   |       2       |  (3 tabs)      |   1   |       |  (3 tabs)
//   +---------------+                +-------+-------+
//   |   2   |   3   |  (4 tabs)      |   1   |   3   |  (4 tabs)
//
// Like a two-tab split, `split_ratio` divides the first two tabs along the
// layout's axis. `grid_ratio` divides the first two tabs from the others along
// the crossing axis.
namespace split_view {

// The cell of the 2x2 grid that a tab of a split occupies. Columns and rows are
// counted from the top leading corner, and a span of 2 covers the whole row or
// column.
struct GridCell {
  int column = 0;
  int row = 0;
  int column_span = 1;
  int row_span = 1;

  friend bool operator==(const GridCell&, const GridCell&) = default;
};

// Returns true when a split of `tab_count` tabs is laid out as a grid.
bool IsGridSplit(size_t tab_count);

// Returns the cell of the tab at `index` in a grid split of `tab_count` tabs.
// `IsGridSplit(tab_count)` must be true and `index` less than `tab_count`.
GridCell GetGridCell(split_tabs::SplitTabLayout layout,
                     size_t tab_count,
                     size_t index);

// Returns the accessible label format string for the tab at `index` of a split
// of `tab_count` tabs, or nullopt when the split isn't a grid.
std::optional<int> GetAccessibleTabLabelFormatStringForGrid(
    split_tabs::SplitTabLayout layout,
    size_t tab_count,
    size_t index);

}  // namespace split_view

#endif  // BRAVE_BROWSER_UI_SPLIT_VIEW_SPLIT_VIEW_GRID_H_
