/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/views/tabs/tab/tab_accessibility.h"

#include <cstddef>
#include <optional>

#include "brave/browser/ui/split_view/split_view_grid.h"
#include "components/split_tabs/split_tab_visual_data.h"

namespace {

// Defined in the upstream file.
int GetAccessibleTabLabelFormatStringForSplit(split_tabs::SplitTabLayout layout,
                                              int tab_index_in_split);

// Upstream only knows the two views of a split of two tabs.
int BraveGetAccessibleTabLabelFormatStringForSplit(
    split_tabs::SplitTabLayout layout,
    size_t tab_count,
    int tab_index_in_split) {
  if (const std::optional<int> grid_format_string =
          split_view::GetAccessibleTabLabelFormatStringForGrid(
              layout, tab_count, static_cast<size_t>(tab_index_in_split))) {
    return *grid_format_string;
  }
  return GetAccessibleTabLabelFormatStringForSplit(layout, tab_index_in_split);
}

}  // namespace

#include <chrome/browser/ui/views/tabs/tab/tab_accessibility.cc>
