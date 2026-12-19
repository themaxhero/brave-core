/* Copyright (c) 2022 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "chrome/browser/ui/views/tabs/tab_strip.h"

#include <cmath>
#include <vector>

#include "brave/browser/ui/tabs/public/vertical_tab_controller.h"
#include "brave/browser/ui/views/tabs/brave_tab.h"
#include "brave/browser/ui/views/tabs/brave_tab_group_header.h"
#include "brave/browser/ui/views/tabs/brave_tab_hover_card_controller.h"
#include "brave/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "chrome/browser/ui/ui_features.h"
#include "chrome/browser/ui/views/tabs/browser_tab_strip_controller.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_context.h"
#include "chrome/browser/ui/views/tabs/dragging/tab_drag_controller.h"
#include "chrome/browser/ui/views/tabs/tab_container.h"
#include "chrome/browser/ui/views/tabs/tab_container_impl.h"
#include "chrome/browser/ui/views/tabs/tab_slot_controller.h"

#if BUILDFLAG(IS_WIN)
#include "ui/gfx/win/hwnd_util.h"
#endif

namespace {

// Returns the adjacent tabs that share `tab`'s split, in model order. Upstream
// only supports splits of two tabs.
std::vector<Tab*> BraveGetTabsInSplit(const Tab& tab) {
  TabSlotController* controller = tab.controller();
  Tab* current_tab = controller->GetAdjacentTab(&tab, 0);
  if (!current_tab) {
    return {};
  }

  std::vector<Tab*> tabs_in_split = {current_tab};
  for (Tab* start_tab = controller->GetAdjacentTab(current_tab, -1);
       start_tab && start_tab->split() == tab.split();
       start_tab = controller->GetAdjacentTab(start_tab, -1)) {
    tabs_in_split.insert(tabs_in_split.begin(), start_tab);
  }
  for (Tab* end_tab = controller->GetAdjacentTab(current_tab, 1);
       end_tab && end_tab->split() == tab.split();
       end_tab = controller->GetAdjacentTab(end_tab, 1)) {
    tabs_in_split.push_back(end_tab);
  }

  if (tabs_in_split.size() < 2) {
    return {};
  }
  return tabs_in_split;
}

}  // namespace

// Overrides TabContainer::TabInsertionParams construction in
// TabStrip::AddTabsAt
#define param(TAB, MODEL_INDEX, PINNED) \
  param(std::make_unique<BraveTab>(tab_data.handle, this), MODEL_INDEX, PINNED)

#define TabContainerImpl BraveTabContainer
#define TabHoverCardController BraveTabHoverCardController

// Macros for TabDragContextImpl. TabDragContextImpl is in anonymous namespace
// and it's used in the tab_strip.cc file at the same time. Because of this,
// the class is really hard to be extended with inheritance, so using patch file
// seems to be the most efficient way for now. If we could split this into
// another file or child class, that'd be great.
#define BRAVE_TAB_DRAG_CONTEXT_IMPL_CALCULATE_INSERTION_INDEX               \
  if (auto* vertical_tab_controller = VerticalTabController::From(          \
          tab_strip_->GetBrowserWindowInterface());                         \
      vertical_tab_controller &&                                            \
      vertical_tab_controller->ShouldShowBraveVerticalTabs()) {             \
    tabs::UpdateInsertionIndexForVerticalTabs(                              \
        dragged_bounds, first_dragged_tab_index, num_dragged_tabs,          \
        GetTabAt(first_dragged_tab_index)->group().has_value(),             \
        candidate_index, tab_strip_->controller_.get(),                     \
        tab_strip_->tab_container_.get(), min_distance, min_distance_index, \
        tab_strip_);                                                        \
    continue;                                                               \
  }

#define BRAVE_TAB_DRAG_CONTEXT_IMPL_CALCULATE_BOUNDS_FOR_DRAGGED_VIEWS      \
  if (auto* vertical_tab_controller = VerticalTabController::From(          \
          tab_strip_->GetBrowserWindowInterface());                         \
      vertical_tab_controller &&                                            \
      vertical_tab_controller->ShouldShowBraveVerticalTabs()) {             \
    return tabs::CalculateBoundsForVerticalDraggedViews(views, tab_strip_); \
  }

#include <chrome/browser/ui/views/tabs/tab_strip.cc>

#undef BRAVE_TAB_DRAG_CONTEXT_IMPL_CALCULATE_BOUNDS_FOR_DRAGGED_VIEWS
#undef BRAVE_TAB_DRAG_CONTEXT_IMPL_CALCULATE_INSERTION_INDEX
#undef TabHoverCardController
#undef TabContainerImpl
#undef param

bool TabStrip::ShouldAlwaysHideCloseButton() const {
  return false;
}

bool TabStrip::CanCloseTabViaMiddleButtonClick() const {
  return true;
}

bool TabStrip::IsVerticalTabsFloating() const {
  return false;
}

bool TabStrip::IsVerticalTabsAnimatingButNotFinalState() const {
  return false;
}

bool TabStrip::ShouldPaintTabAccent(const Tab* tab) const {
  return false;
}

std::optional<TabAccentColors> TabStrip::GetTabAccentColors(
    const Tab* tab) const {
  return std::nullopt;
}

ui::ImageModel TabStrip::GetTabAccentIcon(const Tab* tab) const {
  return ui::ImageModel();
}

bool TabStrip::ShouldAlwaysShowMiniTabAccent() const {
  return false;
}

int TabStrip::GetTreeHeight(const tree_tab::TreeTabNodeId& id) const {
  return 0;
}

const tabs::TreeTabNode* TabStrip::GetTreeTabNode(
    const tree_tab::TreeTabNodeId& id) const {
  return nullptr;
}

bool TabStrip::IsInCollapsedTreeTabNode(
    const tree_tab::TreeTabNodeId& id) const {
  return false;
}

brave_tabs::TabMinWidthMode TabStrip::GetTabMinWidthMode() const {
  return brave_tabs::TabMinWidthMode::kDefault;
}

bool TabStrip::IsHorizontalScrollingEnabled() const {
  return false;
}
