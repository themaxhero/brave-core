/* Copyright (c) 2026 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/views/frame/split_view/brave_multi_contents_grid_resize_area.h"

#include <memory>

#include "base/check.h"
#include "base/i18n/number_formatting.h"
#include "base/i18n/rtl.h"
#include "base/numerics/safe_conversions.h"
#include "chrome/browser/ui/views/frame/multi_contents_resize_area.h"
#include "chrome/grit/generated_resources.h"
#include "components/split_tabs/split_tab_visual_data.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/metadata/metadata_impl_macros.h"
#include "ui/events/event.h"
#include "ui/gfx/geometry/size.h"
#include "ui/views/accessibility/view_accessibility.h"
#include "ui/views/layout/flex_layout.h"

namespace {

// Same as the ones of MultiContentsResizeArea.
constexpr int kHandleOffAxisSize = 24;
constexpr int kResizeIncrement = 50;

}  // namespace

BraveMultiContentsGridResizeArea::BraveMultiContentsGridResizeArea(
    Delegate* delegate)
    : views::ResizeArea(this), delegate_(delegate) {
  CHECK(delegate_);
  flex_layout_manager_ =
      SetLayoutManager(std::make_unique<views::FlexLayout>());
  flex_layout_manager_->SetMainAxisAlignment(views::LayoutAlignment::kCenter)
      .SetCrossAxisAlignment(views::LayoutAlignment::kCenter);

  resize_handle_ = AddChildView(std::make_unique<MultiContentsResizeHandle>());

  // A side by side grid, the default layout, resizes its rows.
  set_axis(Axis::kVertical);
  OnAxisUpdated();
}

BraveMultiContentsGridResizeArea::~BraveMultiContentsGridResizeArea() = default;

void BraveMultiContentsGridResizeArea::SetSplitLayout(
    split_tabs::SplitTabLayout layout) {
  const Axis old_axis = axis();
  set_axis(layout == split_tabs::SplitTabLayout::kSideBySide
               ? Axis::kVertical
               : Axis::kHorizontal);
  if (axis() != old_axis) {
    OnAxisUpdated();
  }
}

void BraveMultiContentsGridResizeArea::OnGestureEvent(ui::GestureEvent* event) {
  // Like MultiContentsResizeArea in Brave, a double tap evens out the sizes.
  if (!is_resizing() && event->type() == ui::EventType::kGestureTap &&
      event->details().tap_count() == 2) {
    delegate_->ResetGridRatio();
  }
  views::ResizeArea::OnGestureEvent(event);
}

void BraveMultiContentsGridResizeArea::OnMouseReleased(
    const ui::MouseEvent& event) {
  if (!is_resizing() && event.IsOnlyLeftMouseButton() &&
      event.GetClickCount() == 2) {
    delegate_->ResetGridRatio();
  }
  views::ResizeArea::OnMouseReleased(event);
}

bool BraveMultiContentsGridResizeArea::OnKeyPressed(const ui::KeyEvent& event) {
  int resize_amount = 0;
  if (event.key_code() == DecreaseKeyCode()) {
    resize_amount = -kResizeIncrement;
  } else if (event.key_code() == IncreaseKeyCode()) {
    resize_amount = kResizeIncrement;
  }

  if (resize_amount == 0) {
    return false;
  }

  delegate_->OnGridResize(resize_amount, /*done_resizing=*/true);

  if (delegate_->GetGridSize() > 0) {
    const int start_percent = base::ClampRound(delegate_->GetGridRatio() * 100);
    const int end_percent = 100 - start_percent;

    auto [start_label_id, end_label_id] = GetAccessibleAlertStringIds();
    const int alert_string_id =
        axis() == Axis::kHorizontal
            ? IDS_SPLIT_VIEW_RESIZE_ACCESSIBLE_ALERT
            : IDS_SPLIT_VIEW_RESIZE_ACCESSIBLE_ALERT_STACKED;
    GetViewAccessibility().AnnounceText(l10n_util::GetStringFUTF16(
        alert_string_id, l10n_util::GetStringUTF16(start_label_id),
        base::FormatPercent(start_percent),
        l10n_util::GetStringUTF16(end_label_id),
        base::FormatPercent(end_percent)));
  }
  return true;
}

void BraveMultiContentsGridResizeArea::OnMouseMoved(
    const ui::MouseEvent& event) {
  resize_handle_->UpdateVisibility();
}

void BraveMultiContentsGridResizeArea::OnMouseExited(
    const ui::MouseEvent& event) {
  resize_handle_->UpdateVisibility();
}

void BraveMultiContentsGridResizeArea::SetVisible(bool visible) {
  views::View::SetVisible(visible);
  resize_handle_->UpdateVisibility();
}

void BraveMultiContentsGridResizeArea::OnResize(int resize_amount,
                                                bool done_resizing) {
  delegate_->OnGridResize(resize_amount, done_resizing);
}

void BraveMultiContentsGridResizeArea::OnAxisUpdated() {
  flex_layout_manager_->SetOrientation(
      axis() == Axis::kHorizontal ? views::LayoutOrientation::kVertical
                                  : views::LayoutOrientation::kHorizontal);

  gfx::Size preferred_size(
      MultiContentsResizeArea::kHandleResizeAxisSize +
          MultiContentsResizeArea::kHandleResizeAxisPadding,
      kHandleOffAxisSize);
  gfx::Size resize_handle_preferred_size(
      MultiContentsResizeArea::kHandleResizeAxisSize, kHandleOffAxisSize);
  if (axis() == Axis::kVertical) {
    preferred_size.Transpose();
    resize_handle_preferred_size.Transpose();
  }
  SetPreferredSize(preferred_size);
  resize_handle_->SetPreferredSize(resize_handle_preferred_size);
}

ui::KeyboardCode BraveMultiContentsGridResizeArea::DecreaseKeyCode() const {
  return axis() == Axis::kHorizontal
             ? (base::i18n::IsRTL() ? ui::VKEY_RIGHT : ui::VKEY_LEFT)
             : ui::VKEY_UP;
}

ui::KeyboardCode BraveMultiContentsGridResizeArea::IncreaseKeyCode() const {
  return axis() == Axis::kHorizontal
             ? (base::i18n::IsRTL() ? ui::VKEY_LEFT : ui::VKEY_RIGHT)
             : ui::VKEY_DOWN;
}

std::pair<int, int>
BraveMultiContentsGridResizeArea::GetAccessibleAlertStringIds() const {
  if (axis() == Axis::kVertical) {
    return {IDS_SPLIT_VIEW_RESIZE_TOP_SIDE_ACCESSIBLE_ALERT,
            IDS_SPLIT_VIEW_RESIZE_BOTTOM_SIDE_ACCESSIBLE_ALERT};
  }
  if (base::i18n::IsRTL()) {
    return {IDS_SPLIT_VIEW_RESIZE_RIGHT_SIDE_ACCESSIBLE_ALERT,
            IDS_SPLIT_VIEW_RESIZE_LEFT_SIDE_ACCESSIBLE_ALERT};
  }
  return {IDS_SPLIT_VIEW_RESIZE_LEFT_SIDE_ACCESSIBLE_ALERT,
          IDS_SPLIT_VIEW_RESIZE_RIGHT_SIDE_ACCESSIBLE_ALERT};
}

BEGIN_METADATA(BraveMultiContentsGridResizeArea)
END_METADATA
