/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/frame/split_view/brave_multi_contents_view.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include "base/check.h"
#include "base/check_op.h"
#include "base/i18n/rtl.h"
#include "brave/browser/ui/split_view/split_view_grid.h"
#include "brave/browser/ui/tabs/brave_tab_strip_model.h"
#include "brave/browser/ui/views/frame/split_view/brave_contents_container_view.h"
#include "brave/browser/ui/views/frame/split_view/brave_multi_contents_grid_resize_area.h"
#include "chrome/browser/devtools/devtools_ui_controller.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/layout_constants.h"
#include "chrome/browser/ui/views/frame/browser_view.h"
#include "chrome/browser/ui/views/frame/contents_web_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_background_view.h"
#include "chrome/browser/ui/views/frame/multi_contents_resize_area.h"
#include "chrome/browser/ui/views/frame/multi_contents_view_delegate.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "components/tabs/public/tab_interface.h"
#include "content/public/browser/web_contents.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/gfx/geometry/rect.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/controls/webview/webview.h"
#include "ui/views/layout/layout_provider.h"
#include "ui/views/widget/widget.h"

namespace {

// Returns |corner_radii| with the corners that meet the split divider replaced
// by the smaller border radius. Which corners those are depends on |layout|:
// the divider is vertical for kSideBySide and horizontal for kStacked.
gfx::RoundedCornersF GetSplitContentsCornerRadii(
    const gfx::RoundedCornersF& corner_radii,
    split_tabs::SplitTabLayout layout,
    bool is_first,
    bool is_last) {
  if (corner_radii.IsEmpty()) {
    return corner_radii;
  }

  const float adjacent_edge_radius =
      views::LayoutProvider::Get()->GetCornerRadiusMetric(
          views::ShapeContextTokensOverride::kRoundedCornersBorderRadius);

  gfx::RoundedCornersF split_radii = corner_radii;
  if (layout == split_tabs::SplitTabLayout::kSideBySide) {
    // In RTL, the first split view is on the right and the last is on the left.
    // Swap directions before setting the visual right and left radii.
    if (base::i18n::IsRTL()) {
      is_last = std::exchange(is_first, is_last);
    }

    if (!is_first) {
      split_radii.set_upper_left(adjacent_edge_radius);
      split_radii.set_lower_left(adjacent_edge_radius);
    }
    if (!is_last) {
      split_radii.set_upper_right(adjacent_edge_radius);
      split_radii.set_lower_right(adjacent_edge_radius);
    }
  } else {
    if (!is_first) {
      split_radii.set_upper_left(adjacent_edge_radius);
      split_radii.set_upper_right(adjacent_edge_radius);
    }
    if (!is_last) {
      split_radii.set_lower_left(adjacent_edge_radius);
      split_radii.set_lower_right(adjacent_edge_radius);
    }
  }

  return split_radii;
}

// Returns |corner_radii| with the corners of |cell| that are inside the grid
// replaced by the smaller border radius.
gfx::RoundedCornersF GetGridContentsCornerRadii(
    const gfx::RoundedCornersF& corner_radii,
    const split_view::GridCell& cell) {
  if (corner_radii.IsEmpty()) {
    return corner_radii;
  }

  const float adjacent_edge_radius =
      views::LayoutProvider::Get()->GetCornerRadiusMetric(
          views::ShapeContextTokensOverride::kRoundedCornersBorderRadius);

  // Columns are counted from the leading edge, which is the right one in RTL.
  bool on_left_edge = cell.column == 0;
  bool on_right_edge = cell.column + cell.column_span == 2;
  if (base::i18n::IsRTL()) {
    std::swap(on_left_edge, on_right_edge);
  }
  const bool on_top_edge = cell.row == 0;
  const bool on_bottom_edge = cell.row + cell.row_span == 2;

  gfx::RoundedCornersF grid_radii = corner_radii;
  if (!on_top_edge || !on_left_edge) {
    grid_radii.set_upper_left(adjacent_edge_radius);
  }
  if (!on_top_edge || !on_right_edge) {
    grid_radii.set_upper_right(adjacent_edge_radius);
  }
  if (!on_bottom_edge || !on_left_edge) {
    grid_radii.set_lower_left(adjacent_edge_radius);
  }
  if (!on_bottom_edge || !on_right_edge) {
    grid_radii.set_lower_right(adjacent_edge_radius);
  }
  return grid_radii;
}

gfx::Rect Transpose(const gfx::Rect& rect) {
  return gfx::Rect(rect.y(), rect.x(), rect.height(), rect.width());
}

// Keeps both sizes splitting `total_size` at least `min_size`, like
// MultiContentsView::ClampToMinSize().
int ClampStartSize(int start_size, int total_size, int min_size) {
  if (start_size < min_size) {
    return min_size;
  }
  if (total_size - start_size < min_size) {
    return total_size - min_size;
  }
  return start_size;
}

}  // namespace

// static
BraveMultiContentsView* BraveMultiContentsView::From(MultiContentsView* view) {
  CHECK(view);
  return static_cast<BraveMultiContentsView*>(view);
}

BraveMultiContentsView::BraveMultiContentsView(
    BrowserView* browser_view,
    std::unique_ptr<MultiContentsViewDelegate> delegate)
    : MultiContentsView(browser_view, std::move(delegate)) {
  // Keep the grid resize area right after the last contents container view in
  // the focus order.
  const size_t index = GetIndexOf(contents_container_views_.back()).value() + 1;
  grid_resize_area_ = AddChildViewAt(
      std::make_unique<BraveMultiContentsGridResizeArea>(this), index);
  grid_resize_area_->SetVisible(false);
}

BraveMultiContentsView::~BraveMultiContentsView() {
  grid_resize_area_ = nullptr;
}

void BraveMultiContentsView::PrepareSplitContents(
    const std::vector<content::WebContents*>& split_contents) {
  CHECK_GE(split_contents.size(), 2u);
  CHECK_LE(split_contents.size(), contents_container_views_.size());

  for (size_t i = 0; i < contents_container_views_.size(); ++i) {
    ContentsWebView* contents_view =
        contents_container_views_[i]->contents_view();
    content::WebContents* web_contents = contents_view->web_contents();
    if (!web_contents ||
        (i < split_contents.size() && split_contents[i] == web_contents)) {
      continue;
    }

    // A web contents can only be attached to one view, so detach it from this
    // one before it moves to another. The others are replaced as usual.
    if (i >= split_contents.size() ||
        std::ranges::contains(split_contents, web_contents)) {
      contents_view->SetWebContents(nullptr);
    }
  }

  for (size_t i = split_contents.size(); i < contents_container_views_.size();
       ++i) {
    contents_container_views_[i]->SetVisible(false);
  }
}

bool BraveMultiContentsView::IsGridSplitView() const {
  return split_view::IsGridSplit(GetSplitTabCount());
}

size_t BraveMultiContentsView::GetSplitTabCount() const {
  if (!IsInSplitView()) {
    return 1u;
  }
  return static_cast<size_t>(std::ranges::count_if(
      contents_container_views_,
      [](const ContentsContainerView* view) { return view->GetVisible(); }));
}

void BraveMultiContentsView::CloseSplitView() {
  if (!IsInSplitView()) {
    return;
  }

  // Upstream keeps the first contents container view for the active tab, and
  // only knows how to move it from the second one.
  if (active_index_ >= 2) {
    SwapContentsContainerViews(0, static_cast<size_t>(active_index_));
  }
  for (size_t i = 2; i < contents_container_views_.size(); ++i) {
    contents_container_views_[i]->contents_view()->SetWebContents(nullptr);
    contents_container_views_[i]->SetVisible(false);
  }

  MultiContentsView::CloseSplitView();
  UpdateGridResizeArea();
}

void BraveMultiContentsView::SetActiveIndex(int index) {
  MultiContentsView::SetActiveIndex(index);

  // Upstream only updates the active contents view and the one it considers
  // inactive.
  for (size_t i = 0; i < contents_container_views_.size(); ++i) {
    if (static_cast<int>(i) != index) {
      contents_container_views_[i]
          ->contents_view()
          ->set_is_primary_web_contents_for_window(false);
    }
  }
}

void BraveMultiContentsView::UpdateSplitVisualData(
    const split_tabs::SplitTabVisualData& visual_data) {
  const split_tabs::SplitTabLayout old_layout = GetSplitLayout();
  MultiContentsView::UpdateSplitVisualData(visual_data);
  UpdateGridResizeArea();

  // The corners of each contents depend on the layout.
  if (contents_corner_radii_ && old_layout != GetSplitLayout()) {
    UpdateContentsCornerRadii(*contents_corner_radii_);
  }
}

void BraveMultiContentsView::OnGridResize(int resize_amount,
                                          bool done_resizing) {
  if (!IsGridSplitView()) {
    return;
  }

  // Rows are resized for a side by side grid, and columns for a stacked one.
  const bool is_side_by_side =
      GetSplitLayout() == split_tabs::SplitTabLayout::kSideBySide;
  auto get_size = [is_side_by_side](const ContentsContainerView* view) {
    return is_side_by_side ? view->height() : view->width();
  };

  const int start_size = get_size(contents_container_views_[0]);
  if (!initial_grid_start_size_on_resize_.has_value()) {
    initial_grid_start_size_on_resize_ = start_size;
  }
  const double total_size = start_size + get_size(contents_container_views_[2]);
  const double new_start_size =
      initial_grid_start_size_on_resize_.value() + resize_amount;
  if (done_resizing) {
    initial_grid_start_size_on_resize_ = std::nullopt;
  }

  if (total_size <= 0) {
    return;
  }
  UpdateGridRatio(
      std::clamp(CalculateRatioWithSnapPoints(new_start_size, total_size), 0.0,
                 1.0),
      done_resizing);
}

void BraveMultiContentsView::ResetGridRatio() {
  UpdateGridRatio(0.5, /*done_resizing=*/true);
}

double BraveMultiContentsView::GetGridRatio() const {
  return visual_data_.grid_ratio();
}

int BraveMultiContentsView::GetGridSize() const {
  return GetSplitLayout() == split_tabs::SplitTabLayout::kSideBySide ? height()
                                                                     : width();
}

void BraveMultiContentsView::UpdateGridRatio(double grid_ratio,
                                             bool done_resizing) {
  // Resize the split shown, which isn't the active tab's while a web panel is
  // active.
  content::WebContents* web_contents =
      contents_container_views_[0]->contents_view()->web_contents();
  tabs::TabInterface* tab =
      web_contents ? tabs::TabInterface::MaybeGetFromContents(web_contents)
                   : nullptr;
  if (!tab || !tab->GetSplit()) {
    return;
  }

  static_cast<BraveTabStripModel*>(
      tab->GetBrowserWindowInterface()->GetTabStripModel())
      ->UpdateSplitGridRatio(*tab->GetSplit(), grid_ratio,
                             /*is_intermediate=*/!done_resizing);
}

void BraveMultiContentsView::CalculateGridLayout(
    views::ProposedLayout& layouts) const {
  const size_t tab_count = GetSplitTabCount();
  if (!split_view::IsGridSplit(tab_count)) {
    for (size_t i = 2; i < contents_container_views_.size(); ++i) {
      layouts.child_layouts.emplace_back(contents_container_views_[i].get(),
                                         false, gfx::Rect());
    }
    layouts.child_layouts.emplace_back(grid_resize_area_.get(), false,
                                       gfx::Rect());
    return;
  }

  views::ChildLayout* first_layout =
      layouts.GetLayoutFor(contents_container_views_[0].get());
  views::ChildLayout* resize_layout = layouts.GetLayoutFor(resize_area_.get());
  views::ChildLayout* second_layout =
      layouts.GetLayoutFor(contents_container_views_[1].get());
  CHECK(first_layout && resize_layout && second_layout);

  // The space the base class split between the first two tabs.
  gfx::Rect available_space = first_layout->bounds;
  available_space.Union(resize_layout->bounds);
  available_space.Union(second_layout->bounds);

  // Lay out the grid as side by side. A stacked grid is its transpose.
  const bool is_side_by_side =
      GetSplitLayout() == split_tabs::SplitTabLayout::kSideBySide;
  const gfx::Rect area =
      is_side_by_side ? available_space : Transpose(available_space);
  const gfx::Size resize_size = resize_area_->GetPreferredSize();
  const gfx::Size grid_resize_size = grid_resize_area_->GetPreferredSize();
  const int resize_width =
      is_side_by_side ? resize_size.width() : resize_size.height();
  const int grid_resize_height =
      is_side_by_side ? grid_resize_size.height() : grid_resize_size.width();

  // Columns, divided by the split ratio.
  const int columns_width = area.width() - resize_width;
  const int start_width =
      ClampStartSize(std::round(visual_data_.split_ratio() * columns_width),
                     columns_width, GetMinViewSize(available_space));
  const int column_x[] = {area.x(), area.x() + start_width + resize_width};
  const int column_width[] = {start_width, columns_width - start_width};

  // Rows, divided by the grid ratio.
  const int rows_height = area.height() - grid_resize_height;
  const int min_row_height = std::min(
      min_contents_size_for_testing_.value_or(kMinWebContentsSize),
      std::max(
          kConstrainedMinWebContentsSize,
          static_cast<int>(kMinWebContentsSizePercentage * area.height())));
  const int top_height =
      ClampStartSize(std::round(visual_data_.grid_ratio() * rows_height),
                     rows_height, min_row_height);
  const int row_y[] = {area.y(), area.y() + top_height + grid_resize_height};
  const int row_height[] = {top_height, rows_height - top_height};

  auto to_bounds = [is_side_by_side](const gfx::Rect& rect) {
    return is_side_by_side ? rect : Transpose(rect);
  };

  for (size_t i = 0; i < contents_container_views_.size(); ++i) {
    gfx::Rect bounds;
    if (i < tab_count) {
      const split_view::GridCell cell = split_view::GetGridCell(
          split_tabs::SplitTabLayout::kSideBySide, tab_count, i);
      bounds = to_bounds(gfx::Rect(
          column_x[cell.column], row_y[cell.row],
          cell.column_span == 2 ? area.width() : column_width[cell.column],
          cell.row_span == 2 ? area.height() : row_height[cell.row]));
    }

    ContentsContainerView* view = contents_container_views_[i];
    if (views::ChildLayout* child_layout = layouts.GetLayoutFor(view)) {
      child_layout->bounds = bounds;
    } else {
      layouts.child_layouts.emplace_back(view, view->GetVisible(), bounds);
    }
  }

  // The resize area of the first two tabs crosses the whole grid only when
  // the tabs below them are also split.
  resize_layout->bounds = to_bounds(gfx::Rect(
      area.x() + start_width, area.y(), resize_width,
      tab_count == split_tabs::kMaxTabsInSplit ? area.height() : top_height));
  layouts.child_layouts.emplace_back(
      grid_resize_area_.get(), true,
      to_bounds(gfx::Rect(area.x(), area.y() + top_height, area.width(),
                          grid_resize_height)));
}

void BraveMultiContentsView::UpdateGridResizeArea() {
  grid_resize_area_->SetSplitLayout(GetSplitLayout());
  grid_resize_area_->SetVisible(IsGridSplitView());
}

void BraveMultiContentsView::MaybeFocusInactiveGridContents(
    views::View* focused_view) {
  // Check whether the widget is visible as otherwise during browser hide,
  // inactive web contents gets focus. See crbug.com/419335827
  if (!GetWidget() || !GetWidget()->IsVisible()) {
    return;
  }

  for (size_t i = 0; i < contents_container_views_.size(); ++i) {
    ContentsContainerView* view = contents_container_views_[i];
    if (static_cast<int>(i) != active_index_ && view->GetVisible() &&
        view->Contains(focused_view)) {
      delegate_->WebContentsFocused(view->contents_view()->web_contents());
      return;
    }
  }
}

void BraveMultiContentsView::SwapContentsContainerViews(size_t index1,
                                                        size_t index2) {
  if (index1 == index2) {
    return;
  }
  if (index1 > index2) {
    std::swap(index1, index2);
  }

  // Reorder the child views so that focus order will be consistent with
  // contents_container_views_, like SwapContentsInSplitView().
  ContentsContainerView* start_view = contents_container_views_[index1];
  ContentsContainerView* end_view = contents_container_views_[index2];
  const size_t start_view_child_index = GetIndexOf(start_view).value();
  const size_t end_view_child_index = GetIndexOf(end_view).value();
  ReorderChildView(start_view, end_view_child_index);
  ReorderChildView(end_view, start_view_child_index);

  std::swap(contents_container_views_[index1],
            contents_container_views_[index2]);

  if (active_index_ == static_cast<int>(index1)) {
    active_index_ = static_cast<int>(index2);
  } else if (active_index_ == static_cast<int>(index2)) {
    active_index_ = static_cast<int>(index1);
  }
}

void BraveMultiContentsView::UseContentsContainerViewForWebPanel() {
  if (!contents_container_view_for_web_panel_) {
    contents_container_view_for_web_panel_ =
        AddChildView(std::make_unique<BraveContentsContainerView>(
            browser_view_, /*for_web_panel*/ true));
    contents_container_view_for_web_panel_->SetVisible(false);

    auto& view_map =
        container_focusable_map_[contents_container_view_for_web_panel_];
    auto* contents_view =
        contents_container_view_for_web_panel_->contents_view();
    view_map[contents_view->GetClassName()] = contents_view;

    contents_focused_subscriptions_.push_back(
        contents_container_view_for_web_panel_->contents_view()
            ->AddWebContentsFocusedCallback(base::BindRepeating(
                &BraveMultiContentsView::OnWebContentsFocused,
                base::Unretained(this))));
    DevtoolsUIController::From(browser_view_->browser())
        ->MakeSureControllerExists(contents_container_view_for_web_panel_);
  }
}

void BraveMultiContentsView::SetWebPanelContents(
    content::WebContents* web_contents) {
  CHECK(contents_container_view_for_web_panel_);
  contents_container_view_for_web_panel_->contents_view()->SetWebContents(
      web_contents);
  contents_container_view_for_web_panel_->SetVisible(web_contents);
  UpdateContentsBorderAndOverlay();
}

bool BraveMultiContentsView::IsWebPanelVisible() const {
  CHECK(contents_container_view_for_web_panel_);
  return contents_container_view_for_web_panel_->GetVisible();
}

views::View*
BraveMultiContentsView::GetWebPanelContentsViewForTesting()  // IN-TEST
    const {
  return contents_container_view_for_web_panel_
             ? contents_container_view_for_web_panel_->contents_view()
             : nullptr;
}

void BraveMultiContentsView::SetWebPanelWidth(int width) {
  web_panel_width_ = width;
  InvalidateLayout();
}

void BraveMultiContentsView::SetWebPanelOnLeft(bool left) {
  web_panel_on_left_ = left;
  InvalidateLayout();
}

void BraveMultiContentsView::OnShowActiveContentsDomainChanged() {
  UpdateContentsBorderAndOverlay();
}

void BraveMultiContentsView::UpdateContentsCornerRadii(
    const gfx::RoundedCornersF& corner_radii) {
  contents_corner_radii_ = corner_radii;

  if (contents_container_view_for_web_panel_) {
    contents_container_view_for_web_panel_->SetContentsCornerRadii(
        corner_radii);
  }

  const bool is_in_split = IsInSplitView();
  const size_t tab_count = GetSplitTabCount();
  const bool is_grid = split_view::IsGridSplit(tab_count);
  for (size_t i = 0; i < contents_container_views_.size(); ++i) {
    auto* container_view =
        BraveContentsContainerView::From(contents_container_views_[i]);
    if (is_grid) {
      container_view->SetContentsCornerRadii(
          i < tab_count ? GetGridContentsCornerRadii(
                              corner_radii, split_view::GetGridCell(
                                                GetSplitLayout(), tab_count, i))
                        : corner_radii);
    } else if (is_in_split && i < 2u) {
      // A split of two tabs only shows the first two views.
      const bool is_first = i == 0;
      const bool is_last = i == 1;
      container_view->SetContentsCornerRadii(GetSplitContentsCornerRadii(
          corner_radii, GetSplitLayout(), is_first, is_last));
    } else {
      container_view->SetContentsCornerRadii(corner_radii);
    }
  }

  UpdateContentsBorderAndOverlay();
}

views::ProposedLayout BraveMultiContentsView::CalculateProposedLayout(
    const views::SizeBounds& size_bounds) const {
  if (!size_bounds.is_fully_bounded()) {
    return MultiContentsView::CalculateProposedLayout(size_bounds);
  }

  views::SizeBounds new_size_bounds = size_bounds;

  // Negative to shrink to make room for web panel.
  const int web_panel_width = GetWebPanelWidth();
  new_size_bounds.Enlarge(-web_panel_width, 0);
  views::ProposedLayout layouts =
      MultiContentsView::CalculateProposedLayout(new_size_bounds);
  CalculateGridLayout(layouts);

  // Always hide |background_view_|. Due to layered |background_view_|,
  // our custom border drawn by BraveContentsContainerView is not visible
  // because BraveContentsContainerView doesn't have layer and its parent
  // layer is behind the |background_view_|.
  // We can handle this by having BraveContentsContainerView's own layer but
  // it's resource waste because we don't need |background_view_|. We alreay
  // have CustomBackground that fills contents area with toolbar color.
  auto* background_view_layout = layouts.GetLayoutFor(background_view_.get());
  CHECK(background_view_layout);
  background_view_layout->visible = false;

  if (!contents_container_view_for_web_panel_) {
    return layouts;
  }

  if (web_panel_on_left_) {
    for (auto& layout : layouts.child_layouts) {
      // Move all other views to right to put web panel on left side.
      layout.bounds.Offset(web_panel_width, 0);
    }
  }

  int host_width = size_bounds.width().value();
  int host_height = size_bounds.height().value();
  const int web_panel_x = web_panel_on_left_ ? 0 : host_width - web_panel_width;
  gfx::Rect web_panel_rect(web_panel_x, 0, web_panel_width, host_height);
  layouts.child_layouts.emplace_back(
      contents_container_view_for_web_panel_.get(),
      contents_container_view_for_web_panel_->GetVisible(), web_panel_rect);

  layouts.host_size = gfx::Size(host_width, host_height);
  return layouts;
}

void BraveMultiContentsView::BeforeApplyLayout(
    const views::ProposedLayout& layout) {
  MultiContentsView::BeforeApplyLayout(layout);

  // Upstream only clips the first two contents while animating them. Don't
  // clip the others.
  for (size_t i = 2; i < contents_container_views_.size(); ++i) {
    contents_container_views_[i]->SetTargetContentBounds(std::nullopt);
  }
}

void BraveMultiContentsView::ResetResizeArea() {
  // Give same width on both contents view.
  // Pass true to make delegate save ratio in session service like resizing
  // complete.
  delegate_->ResizeWebContents(0.5, /*done_resizing=*/true);
}

void BraveMultiContentsView::UpdateContentsBorderAndOverlay() {
  if (!contents_container_view_for_web_panel_ ||
      !contents_container_view_for_web_panel_->GetVisible()) {
    MultiContentsView::UpdateContentsBorderAndOverlay();
    return;
  }

  if (!contents_container_view_for_web_panel_->IsActive()) {
    // Web panel is visible but inactive. Hide border of web panel.
    contents_container_view_for_web_panel_->UpdateBorderAndOverlay(
        /*is_in_split*/ false, /*is_active*/ false,
        /*is_highlighted*/ false);
    MultiContentsView::UpdateContentsBorderAndOverlay();
    return;
  }

  // When web panel is active, only it should have active border.
  contents_container_view_for_web_panel_->UpdateBorderAndOverlay(
      /*is_in_split*/ false, /*is_active*/ true,
      /*is_highlighted*/ false);

  for (ContentsContainerView* contents_container_view :
       contents_container_views_) {
    contents_container_view->UpdateBorderAndOverlay(IsInSplitView(),
                                                    /*is_active*/ false,
                                                    /*is_highlighted*/ false);
  }
}

void BraveMultiContentsView::OnWebContentsFocused(views::WebView* web_view) {
  // Early return if web panel is not used.
  if (!contents_container_view_for_web_panel_ ||
      !contents_container_view_for_web_panel_->GetVisible()) {
    if (IsGridSplitView()) {
      MaybeFocusInactiveGridContents(web_view);
      return;
    }
    MultiContentsView::OnWebContentsFocused(web_view);
    return;
  }

  // When a tab is detached, focus manager could make another web contents
  // focused. We don't need to make web contents' tab activated here. Next
  // active tab could be selected by tab strip model and its web contents will
  // get focused.
  if (!GetActiveContentsView()->web_contents()) {
    return;
  }

  // When tab is activated from Tab UI, we don't need to ask activate
  // |web_view|'s contents to TabStripModel again. It's not activated here when
  // activating tab by clicking contents.
  if (auto* tab =
          tabs::TabInterface::MaybeGetFromContents(web_view->web_contents());
      tab && tab->IsActivated()) {
    return;
  }

  // Base class only gives focus for inactive split tab because that inactive
  // split tab could get focused in upstream.
  // With web panel feature, other tabs also could get focused.
  // When web panel has focus, previously active split tab could get focus.
  // Also, web panel's tab also needs focus.
  // So, notify always.
  delegate_->WebContentsFocused(web_view->web_contents());
}

void BraveMultiContentsView::OnNtpFooterFocused(views::WebView* web_view) {
  if (IsGridSplitView()) {
    MaybeFocusInactiveGridContents(web_view);
    return;
  }
  MultiContentsView::OnNtpFooterFocused(web_view);
}

void BraveMultiContentsView::OnActorOverlayFocused(views::WebView* web_view) {
  if (IsGridSplitView()) {
    MaybeFocusInactiveGridContents(web_view);
    return;
  }
  MultiContentsView::OnActorOverlayFocused(web_view);
}

void BraveMultiContentsView::OnReadAnythingOverlayFocused(
    ContentsContainerView* container,
    views::WebView* web_view) {
  if (IsGridSplitView()) {
    MaybeFocusInactiveGridContents(web_view);
    return;
  }
  MultiContentsView::OnReadAnythingOverlayFocused(container, web_view);
}

void BraveMultiContentsView::ExecuteOnEachVisibleContentsView(
    base::RepeatingCallback<void(ContentsWebView*)> callback) {
  if (contents_container_view_for_web_panel_ &&
      contents_container_view_for_web_panel_->GetVisible()) {
    callback.Run(contents_container_view_for_web_panel_->contents_view());
  }

  MultiContentsView::ExecuteOnEachVisibleContentsView(callback);
}

int BraveMultiContentsView::GetWebPanelWidth() const {
  if (!contents_container_view_for_web_panel_ ||
      !contents_container_view_for_web_panel_->GetVisible()) {
    return 0;
  }

  return web_panel_width_;
}

ContentsContainerView* BraveMultiContentsView::GetActiveContentsContainerView()
    const {
  if (is_web_panel_active_) {
    return contents_container_view_for_web_panel_;
  }

  return MultiContentsView::GetActiveContentsContainerView();
}

ContentsWebView* BraveMultiContentsView::GetActiveContentsView() const {
  if (is_web_panel_active_) {
    return contents_container_view_for_web_panel_->contents_view();
  }

  return MultiContentsView::GetActiveContentsView();
}

ContentsContainerView* BraveMultiContentsView::GetContentsContainerViewFor(
    content::WebContents* web_contents) const {
  if (is_web_panel_active_ &&
      contents_container_view_for_web_panel_->contents_view()->web_contents() ==
          web_contents) {
    return contents_container_view_for_web_panel_;
  }

  return MultiContentsView::GetContentsContainerViewFor(web_contents);
}

BEGIN_METADATA(BraveMultiContentsView)
END_METADATA
