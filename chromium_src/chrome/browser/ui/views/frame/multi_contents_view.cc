/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/views/frame/multi_contents_view.h"

#include <memory>
#include <vector>

#include "base/memory/raw_ptr.h"
#include "brave/browser/ui/views/frame/split_view/brave_contents_container_view.h"
#include "chrome/browser/ui/views/frame/contents_container_view.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "ui/views/view.h"

class BrowserView;

namespace {

// Brave splits can hold up to split_tabs::kMaxTabsInSplit tabs, so add a hidden
// contents container view for each tab past the first two. They follow the
// existing ones in the child order to keep the focus order.
void BraveAddGridContentsContainerViews(
    views::View& host,
    BrowserView* browser_view,
    std::vector<raw_ptr<ContentsContainerView, DanglingUntriaged>>&
        contents_container_views) {
  while (contents_container_views.size() < split_tabs::kMaxTabsInSplit) {
    const size_t index =
        host.GetIndexOf(contents_container_views.back()).value() + 1;
    ContentsContainerView* contents_container_view = host.AddChildViewAt(
        std::make_unique<BraveContentsContainerView>(browser_view), index);
    contents_container_view->SetVisible(false);
    contents_container_views.push_back(contents_container_view);
  }
}

}  // namespace

#include <chrome/browser/ui/views/frame/multi_contents_view.cc>
