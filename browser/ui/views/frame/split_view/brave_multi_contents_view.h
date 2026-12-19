/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_VIEW_H_
#define BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_VIEW_H_

#include <memory>
#include <optional>
#include <vector>

#include "base/gtest_prod_util.h"
#include "base/memory/raw_ptr.h"
#include "brave/browser/ui/views/frame/split_view/brave_multi_contents_grid_resize_area.h"
#include "chrome/browser/ui/views/frame/multi_contents_view.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/gfx/geometry/rounded_corners_f.h"

namespace sidebar {
FORWARD_DECLARE_TEST(SidebarBrowserWithWebPanelTest, WebPanelTest);
}  // namespace sidebar

class BraveContentsContainerView;
class BrowserView;
class MultiContentsViewDelegate;

namespace content {
class WebContents;
}  // namespace content

namespace views {
class WebView;
}  // namespace views

class BraveMultiContentsView
    : public MultiContentsView,
      public BraveMultiContentsGridResizeArea::Delegate {
  METADATA_HEADER(BraveMultiContentsView, MultiContentsView)

 public:
  static BraveMultiContentsView* From(MultiContentsView* view);

  BraveMultiContentsView(BrowserView* browser_view,
                         std::unique_ptr<MultiContentsViewDelegate> delegate);
  ~BraveMultiContentsView() override;

  // Prepares the contents container views to show `split_contents`, the
  // contents of a split's tabs in order. Detaches the web contents that would
  // otherwise be shown twice and hides the views past the split's tabs.
  void PrepareSplitContents(
      const std::vector<content::WebContents*>& split_contents);

  // Returns true when showing a split of more than two tabs as a grid.
  bool IsGridSplitView() const;

  void UseContentsContainerViewForWebPanel();
  void SetWebPanelContents(content::WebContents* web_contents);
  bool IsWebPanelVisible() const;

  void SetWebPanelWidth(int width);
  void SetWebPanelOnLeft(bool left);

  void set_web_panel_active(bool active) { is_web_panel_active_ = active; }
  bool is_web_panel_active_for_testing() const { return is_web_panel_active_; }
  views::View* GetWebPanelContentsViewForTesting() const;

  // Notifies the multi-contents view that the browser's active content domain
  // display state has changed.
  void OnShowActiveContentsDomainChanged();

  // Updates the contents area corner radii for the hosted contents areas, based
  // on the specified corner radii for the multi-contents view as a whole.
  void UpdateContentsCornerRadii(const gfx::RoundedCornersF& corner_radii);

  // MultiContentsView:
  // Give web panel's ContentsContainerView/ContentsWebView if
  // |is_web_panel_active_| is true.
  ContentsContainerView* GetActiveContentsContainerView() const override;
  ContentsWebView* GetActiveContentsView() const override;
  ContentsContainerView* GetContentsContainerViewFor(
      content::WebContents* web_contents) const override;
  void CloseSplitView() override;
  void SetActiveIndex(int index) override;
  void UpdateSplitVisualData(
      const split_tabs::SplitTabVisualData& visual_data) override;

  // BraveMultiContentsGridResizeArea::Delegate:
  void OnGridResize(int resize_amount, bool done_resizing) override;
  void ResetGridRatio() override;
  double GetGridRatio() const override;
  int GetGridSize() const override;

 private:
  friend class SplitViewBrowserTest;
  friend class SpeedReaderWithSplitViewBrowserTest;
  FRIEND_TEST_ALL_PREFIXES(SplitViewBrowserTest, BraveMultiContentsViewTest);
  FRIEND_TEST_ALL_PREFIXES(sidebar::SidebarBrowserWithWebPanelTest,
                           WebPanelTest);

  // MultiContentsView:
  views::ProposedLayout CalculateProposedLayout(
      const views::SizeBounds& size_bounds) const override;
  void BeforeApplyLayout(const views::ProposedLayout& layout) override;
  void ResetResizeArea() override;
  void UpdateContentsBorderAndOverlay() override;
  void OnWebContentsFocused(views::WebView* web_view) override;
  void OnNtpFooterFocused(views::WebView* web_view) override;
  void OnActorOverlayFocused(views::WebView* web_view) override;
  void OnReadAnythingOverlayFocused(ContentsContainerView* container,
                                    views::WebView* web_view) override;
  void ExecuteOnEachVisibleContentsView(
      base::RepeatingCallback<void(ContentsWebView*)> callback) override;

  int GetWebPanelWidth() const;

  // Returns the number of tabs of the split shown, or 1 when not in split.
  size_t GetSplitTabCount() const;

  // Replaces the bounds of the contents container views and resize areas in
  // `layouts`, computed by the base class for two tabs, with a grid when
  // showing more than two tabs.
  void CalculateGridLayout(views::ProposedLayout& layouts) const;

  void UpdateGridResizeArea();

  // Notifies the split's tab that a view hosted by the contents container view
  // holding `focused_view` got focus, unless that container is the active one.
  void MaybeFocusInactiveGridContents(views::View* focused_view);

  // Swaps the contents container views at `index1` and `index2`.
  void SwapContentsContainerViews(size_t index1, size_t index2);

  void UpdateGridRatio(double grid_ratio, bool done_resizing);

  views::View* grid_resize_area_for_testing() const {
    return grid_resize_area_;
  }

  std::vector<ContentsContainerView*> contents_container_views_for_testing()
      const {
    return std::vector<ContentsContainerView*>(
        contents_container_views_.begin(), contents_container_views_.end());
  }

  raw_ptr<BraveMultiContentsGridResizeArea> grid_resize_area_ = nullptr;
  std::optional<int> initial_grid_start_size_on_resize_;

  // The corner radii last given to UpdateContentsCornerRadii(), applied again
  // when the split layout changes.
  std::optional<gfx::RoundedCornersF> contents_corner_radii_;

  int web_panel_width_ = 0;
  bool web_panel_on_left_ = false;

  // true when web panel is activated.
  bool is_web_panel_active_ = false;
  raw_ptr<BraveContentsContainerView> contents_container_view_for_web_panel_ =
      nullptr;
};

#endif  // BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_VIEW_H_
