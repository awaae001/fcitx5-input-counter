// SPDX-License-Identifier: MIT

//! Exports the shared-library entry point expected by Fcitx.

#include "addon/addon.h"

#include <fcitx-utils/i18n.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addonmanager.h>

namespace inputcounter {

class AddonFactory final : public fcitx::AddonFactory {
public:
  fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
    fcitx::registerDomain(FCITX_GETTEXT_DOMAIN, INPUT_COUNTER_LOCALEDIR);
    return new Addon(manager);
  }
};

} // namespace inputcounter

FCITX_ADDON_FACTORY(inputcounter::AddonFactory)
