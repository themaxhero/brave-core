/* Copyright (c) 2019 The Brave Authors. All rights reserved.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this file,
 * You can obtain one at http://mozilla.org/MPL/2.0/. */

#include "brave/browser/ui/browser_commands.h"

#include <algorithm>
#include <optional>
#include <vector>

#include "base/check.h"
#include "brave/browser/ui/tabs/brave_tab_strip_model.h"
#include "brave/components/commander/common/buildflags/buildflags.h"
#include "brave/components/tor/buildflags/buildflags.h"
#include "chrome/browser/profiles/profile.h"
#include "chrome/browser/ui/browser_commands.h"
#include "chrome/browser/ui/browser_window/public/browser_window_interface.h"
#include "chrome/browser/ui/tabs/tab_strip_model.h"
#include "chrome/common/webui_url_constants.h"
#include "components/split_tabs/split_tab_id.h"
#include "components/tabs/public/split_tab_data.h"
#include "components/tabs/public/tab_interface.h"

class ReadingListModel;

namespace {

// Returns true if the reload was handled by Brave (a new Tor connection was
// triggered) and the caller should return early.
bool BraveMaybeHandleReloadBypassingCache(BrowserWindowInterface* browser) {
#if BUILDFLAG(ENABLE_TOR)
  Profile* profile = browser->GetProfile();
  DCHECK(profile);
  // NewTorConnectionForSite will do hard reload after obtaining new identity
  if (profile->IsTor()) {
    brave::NewTorConnectionForSite(browser);
    return true;
  }
#endif  // BUILDFLAG(ENABLE_TOR)
  return false;
}

// Returns the number of tabs in the split holding `tab`, or 1 when `tab` isn't
// split. Brave splits can hold more than two tabs.
size_t BraveGetSplitTabCount(const TabStripModel* tab_strip_model,
                             const tabs::TabInterface* tab) {
  const std::optional<split_tabs::SplitTabId> split_id = tab->GetSplit();
  if (!split_id) {
    return 1u;
  }
  return tab_strip_model->GetSplitData(*split_id)->ListTabs().size();
}

// DuplicateSplit() removes the active index because AddToNewSplit() adds the
// active tab back. That only works with one other tab, so larger splits keep
// all of their indices.
void BraveMaybeEraseActiveIndexForDuplicatedSplit(std::vector<int>& indices,
                                                  int active_index) {
  if (indices.size() != 2u) {
    return;
  }
  indices.erase(std::ranges::find(indices, active_index));
}

}  // namespace

#include <chrome/browser/ui/browser_commands.cc>
