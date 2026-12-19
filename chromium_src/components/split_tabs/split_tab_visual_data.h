// Copyright (c) 2026 The Brave Authors. All rights reserved.
// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this file,
// You can obtain one at https://mozilla.org/MPL/2.0/.

#ifndef BRAVE_CHROMIUM_SRC_COMPONENTS_SPLIT_TABS_SPLIT_TAB_VISUAL_DATA_H_
#define BRAVE_CHROMIUM_SRC_COMPONENTS_SPLIT_TABS_SPLIT_TAB_VISUAL_DATA_H_

#include <cstddef>

#include <components/split_tabs/split_tab_visual_data.h>  // IWYU pragma: export

namespace split_tabs {

// Upstream splits always hold two tabs. Brave lets a split hold up to four,
// laid out as a 2x2 grid.
inline constexpr size_t kMaxTabsInSplit = 4;

}  // namespace split_tabs

#endif  // BRAVE_CHROMIUM_SRC_COMPONENTS_SPLIT_TABS_SPLIT_TAB_VISUAL_DATA_H_
