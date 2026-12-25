// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_SETTINGS_H
#define FCITX5_INPUT_COUNTER_SETTINGS_H

//! Declares the addon options shown in the Fcitx configuration UI.

#include <fcitx-config/configuration.h>
#include <fcitx-config/iniparser.h>
#include <fcitx-config/option.h>
#include <fcitx-config/rawconfig.h>
#include <fcitx-utils/i18n.h>

namespace inputcounter {

template <typename T>
using TooltipOption =
    fcitx::Option<T, fcitx::NoConstrain<T>, fcitx::DefaultMarshaller<T>,
                  fcitx::ToolTipAnnotation>;

// clang-format off
FCITX_CONFIGURATION(
    Settings,
    TooltipOption<bool> steamGameExclusion{
        this,
        "SteamGameFilter",
        _("Exclude raw game keys"),
        true,
        {},
        {},
        {_("Do not count raw keys or input method commits from detected game "
           "input contexts.")}};
    TooltipOption<bool> steamUnknownProgramFallback{
        this,
        "SteamUnknownProgramFallback",
        _("Steam status fallback"),
        true,
        {},
        {},
        {_("Use Steam game running status when the input program cannot be "
           "identified.")}};

    void reload() { fcitx::readAsIni(*this, kConfigPath); }

    void set(const fcitx::RawConfig &config) {
      load(config, true);
      fcitx::safeSaveAsIni(*this, kConfigPath);
    }

  private:
    static constexpr char kConfigPath[] = "conf/inputcounter.conf";
);
// clang-format on

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_SETTINGS_H
