/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/views/frame/tab_modal_dialog_host.h"

#include <algorithm>

#include "chrome/browser/ui/views/frame/contents_container_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"

namespace {

// Returns true when `contents_container_view` is shown below another contents
// container view of the split shown by `multi_contents_view`.
bool BraveIsBottomTabInSplit(
    const MultiContentsView& multi_contents_view,
    const ContentsContainerView* contents_container_view) {
  if (!multi_contents_view.IsInSplitView() || !contents_container_view ||
      !contents_container_view->GetVisible()) {
    return false;
  }

  return std::ranges::any_of(
      multi_contents_view.contents_container_views(),
      [contents_container_view](const ContentsContainerView* view) {
        return view->GetVisible() && view->y() < contents_container_view->y();
      });
}

}  // namespace

#include <chrome/browser/ui/views/frame/tab_modal_dialog_host.cc>
