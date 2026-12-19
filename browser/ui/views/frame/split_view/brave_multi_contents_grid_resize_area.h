/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#ifndef BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_GRID_RESIZE_AREA_H_
#define BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_GRID_RESIZE_AREA_H_

#include <utility>

#include "base/memory/raw_ptr.h"
#include "ui/base/metadata/metadata_header_macros.h"
#include "ui/events/keycodes/keyboard_codes.h"
#include "ui/views/controls/resize_area.h"
#include "ui/views/controls/resize_area_delegate.h"

class MultiContentsResizeHandle;

namespace split_tabs {
enum class SplitTabLayout;
}  // namespace split_tabs

namespace views {
class FlexLayout;
}  // namespace views

// Resizes the rows (side by side) or the columns (stacked) of a split laid out
// as a grid. It crosses the upstream MultiContentsResizeArea, which resizes the
// first two tabs of the split.
//
// It's its own ResizeAreaDelegate to tell the resizes apart from the ones of
// MultiContentsResizeArea. ResizeAreaDelegate comes first so it's constructed
// before ResizeArea gets it.
class BraveMultiContentsGridResizeArea : public views::ResizeAreaDelegate,
                                         public views::ResizeArea {
  METADATA_HEADER(BraveMultiContentsGridResizeArea, views::ResizeArea)

 public:
  class Delegate {
   public:
    // `resize_amount` is relative to the start of the resize.
    virtual void OnGridResize(int resize_amount, bool done_resizing) = 0;
    virtual void ResetGridRatio() = 0;
    virtual double GetGridRatio() const = 0;
    // Returns the size along this area's resize axis of the view hosting the
    // grid.
    virtual int GetGridSize() const = 0;

   protected:
    virtual ~Delegate() = default;
  };

  explicit BraveMultiContentsGridResizeArea(Delegate* delegate);
  BraveMultiContentsGridResizeArea(const BraveMultiContentsGridResizeArea&) =
      delete;
  BraveMultiContentsGridResizeArea& operator=(
      const BraveMultiContentsGridResizeArea&) = delete;
  ~BraveMultiContentsGridResizeArea() override;

  // The grid's rows are resized vertically for a side by side split, and its
  // columns horizontally for a stacked one.
  void SetSplitLayout(split_tabs::SplitTabLayout layout);

  // views::ResizeArea:
  void OnGestureEvent(ui::GestureEvent* event) override;
  void OnMouseReleased(const ui::MouseEvent& event) override;
  bool OnKeyPressed(const ui::KeyEvent& event) override;
  void OnMouseMoved(const ui::MouseEvent& event) override;
  void OnMouseExited(const ui::MouseEvent& event) override;
  void SetVisible(bool visible) override;

  // views::ResizeAreaDelegate:
  void OnResize(int resize_amount, bool done_resizing) override;

 private:
  void OnAxisUpdated();
  ui::KeyboardCode DecreaseKeyCode() const;
  ui::KeyboardCode IncreaseKeyCode() const;
  std::pair<int, int> GetAccessibleAlertStringIds() const;

  raw_ptr<Delegate> delegate_;
  raw_ptr<MultiContentsResizeHandle> resize_handle_ = nullptr;
  raw_ptr<views::FlexLayout> flex_layout_manager_ = nullptr;
};

#endif  // BRAVE_BROWSER_UI_VIEWS_FRAME_SPLIT_VIEW_BRAVE_MULTI_CONTENTS_GRID_RESIZE_AREA_H_
