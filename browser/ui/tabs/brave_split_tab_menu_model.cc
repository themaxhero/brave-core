/* Copyright (c) 2025 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/tabs/brave_split_tab_menu_model.h"

#include <memory>

#include "brave/browser/ui/split_view/split_view_features.h"
#include "brave/browser/ui/tabs/brave_tab_strip_model.h"
#include "brave/components/vector_icons/vector_icons.h"
#include "chrome/browser/ui/tabs/split_tab_util.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "components/grit/brave_components_strings.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/tabs/public/split_tab_data.h"
#include "ui/base/l10n/l10n_util.h"
#include "ui/base/models/image_model.h"
#include "ui/base/models/menu_model.h"

namespace {

bool AreSplitTabLinked(const split_tabs::SplitTabId& split_id,
                       TabStripModel* tab_strip_model) {
  split_tabs::SplitTabData* const split_tab_data =
      tab_strip_model->GetSplitData(split_id);
  return split_tab_data->linked();
}

}  // namespace

std::unique_ptr<SplitTabMenuModel> CreateBraveSplitTabMenuModel(
    TabStripModel* tab_strip_model,
    SplitTabMenuModel::MenuSource source) {
  return std::make_unique<BraveSplitTabMenuModel>(tab_strip_model, source);
}

BraveSplitTabMenuModel::BraveSplitTabMenuModel(
    TabStripModel* tab_strip_model,
    MenuSource menu_source,
    std::optional<int> split_tab_index)
    : SplitTabMenuModel(tab_strip_model, menu_source, split_tab_index) {
  // Remove "Send feedback" and the separator above it.
  auto feedback_command_index =
      GetIndexOfCommandId(GetCommandIdInt(CommandId::kSendFeedback));
  if (feedback_command_index.has_value()) {
    CHECK(feedback_command_index.value() > 1);
    auto separator_index = feedback_command_index.value() - 1;
    CHECK(GetSeparatorTypeAt(separator_index) ==
          ui::MenuSeparatorType::NORMAL_SEPARATOR);
    RemoveItemAt(feedback_command_index.value());
    RemoveItemAt(separator_index);
  }

  if (base::FeatureList::IsEnabled(split_view::features::kSplitViewLink)) {
    AddItem(GetCommandIdInt(CommandId::kToggleLinkState), std::u16string());
  }
}

BraveSplitTabMenuModel::~BraveSplitTabMenuModel() = default;

bool BraveSplitTabMenuModel::IsItemForCommandIdDynamic(int command_id) const {
  const CommandId id = GetCommandIdEnum(command_id);

  // It's not dynamic but handle like that to apply our label/icon via GetXXX().
  if (id == CommandId::kExitSplit) {
    return true;
  }

  // Icon/string can be changed whether it's link or unlink.
  if (id == CommandId::kToggleLinkState) {
    return true;
  }

  return SplitTabMenuModel::IsItemForCommandIdDynamic(command_id);
}

std::u16string BraveSplitTabMenuModel::GetLabelForCommandId(
    int command_id) const {
  const CommandId id = GetCommandIdEnum(command_id);

  if (id == CommandId::kReversePosition) {
    return l10n_util::GetStringUTF16(IDS_IDC_SWAP_SPLIT_VIEW);
  }

  if (id == CommandId::kExitSplit) {
    return l10n_util::GetStringUTF16(IDS_IDC_BREAK_TILE);
  }

  if (id == CommandId::kToggleLinkState) {
    const bool linked = AreSplitTabLinked(GetSplitTabId(), tab_strip_model_);
    return l10n_util::GetStringUTF16(linked ? IDS_IDC_SPLIT_VIEW_UNLINK
                                            : IDS_IDC_SPLIT_VIEW_LINK);
  }

  return SplitTabMenuModel::GetLabelForCommandId(command_id);
}

ui::ImageModel BraveSplitTabMenuModel::GetIconForCommandId(
    int command_id) const {
  const CommandId id = GetCommandIdEnum(command_id);

  if (id == CommandId::kExitSplit) {
    return ui::ImageModel::FromVectorIcon(
        kLeoBrowserSplitViewUnsplitIcon, ui::kColorMenuIcon,
        ui::SimpleMenuModel::kDefaultIconSize);
  }

  if (id == CommandId::kToggleLinkState) {
    const bool linked = AreSplitTabLinked(GetSplitTabId(), tab_strip_model_);
    return ui::ImageModel::FromVectorIcon(
        linked ? kLeoLinkBrokenIcon : kLeoLinkNormalIcon, ui::kColorMenuIcon,
        ui::SimpleMenuModel::kDefaultIconSize);
  }

  return SplitTabMenuModel::GetIconForCommandId(command_id);
}

bool BraveSplitTabMenuModel::IsCommandIdVisible(int command_id) const {
  if (IsCommandForTwoTabSplitOnly(command_id)) {
    return GetTabCountInSplit() == 2u;
  }
  return SplitTabMenuModel::IsCommandIdVisible(command_id);
}

void BraveSplitTabMenuModel::ExecuteCommand(int command_id, int event_flags) {
  if (IsCommandForTwoTabSplitOnly(command_id) && GetTabCountInSplit() != 2u) {
    return;
  }

  const split_tabs::SplitTabId split_id = GetSplitTabId();
  SplitTabMenuModel::ExecuteCommand(command_id, event_flags);

  // The grid ratio is reset along with the split ratio when the orientation
  // changes, as the rows and columns of the grid swap.
  if (command_id == GetCommandIdInt(CommandId::kToggleOrientation) &&
      tab_strip_model_->ContainsSplit(split_id)) {
    static_cast<BraveTabStripModel*>(tab_strip_model_.get())
        ->UpdateSplitGridRatio(split_id, 0.5, /*is_intermediate=*/false);
  }
}

bool BraveSplitTabMenuModel::IsVisibleAt(size_t index) const {
  if (GetTypeAt(index) != ui::MenuModel::TYPE_SEPARATOR) {
    return SplitTabMenuModel::IsVisibleAt(index);
  }

  // Hide separators that would end up leading, trailing or adjacent to another
  // separator once two-tab-only items are hidden.
  bool has_visible_item_before = false;
  for (size_t i = 0; i < index; ++i) {
    if (GetTypeAt(i) != ui::MenuModel::TYPE_SEPARATOR &&
        SplitTabMenuModel::IsVisibleAt(i)) {
      has_visible_item_before = true;
      break;
    }
  }
  bool has_visible_item_after = false;
  for (size_t i = index + 1; i < GetItemCount(); ++i) {
    if (GetTypeAt(i) == ui::MenuModel::TYPE_SEPARATOR) {
      break;
    }
    if (SplitTabMenuModel::IsVisibleAt(i)) {
      has_visible_item_after = true;
      break;
    }
  }
  return has_visible_item_before && has_visible_item_after &&
         SplitTabMenuModel::IsVisibleAt(index);
}

size_t BraveSplitTabMenuModel::GetTabCountInSplit() const {
  return tab_strip_model_->GetSplitData(GetSplitTabId())->ListTabs().size();
}

bool BraveSplitTabMenuModel::IsCommandForTwoTabSplitOnly(int command_id) const {
  return command_id == GetCommandIdInt(CommandId::kReversePosition) ||
         command_id == GetCommandIdInt(CommandId::kCloseStartTab) ||
         command_id == GetCommandIdInt(CommandId::kCloseEndTab) ||
         command_id == GetCommandIdInt(CommandId::kToggleLinkState);
}

const gfx::VectorIcon& BraveSplitTabMenuModel::GetReversePositionIcon(
    split_tabs::SplitTabActiveLocation active_split_tab_location) const {
  switch (active_split_tab_location) {
    case split_tabs::SplitTabActiveLocation::kStart:
      [[fallthrough]];
    case split_tabs::SplitTabActiveLocation::kEnd:
      return kLeoSwapHorizontalIcon;
    default:
      return SplitTabMenuModel::GetReversePositionIcon(
          active_split_tab_location);
  }
}
