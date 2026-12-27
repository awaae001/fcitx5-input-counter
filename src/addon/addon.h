// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_ADDON_H
#define FCITX5_INPUT_COUNTER_ADDON_H

#include <array>
#include <memory>
#include <string_view>

#include <fcitx-utils/eventloopinterface.h>
#include <fcitx-utils/handlertable.h>
#include <fcitx/action.h>
#include <fcitx/addoninstance.h>
#include <fcitx/inputcontextproperty.h>
#include <fcitx/instance.h>

#include "addon/core/ic_dbmanager.h"
#include "addon/core/ic_text.h"
#include "addon/dbus_service.h"
#include "addon/game_input_filter.h"
#include "addon/settings.h"

namespace fcitx {
class AddonManager;
}

namespace inputcounter {

class Addon final : public fcitx::AddonInstance {
public:
  explicit Addon(fcitx::AddonManager *manager);
  ~Addon() override;

  void reloadConfig() override;
  const fcitx::Configuration *getConfig() const override { return &settings_; }
  void setConfig(const fcitx::RawConfig &config) override;

private:
  struct WordState final : public fcitx::InputContextProperty {
    bool inWord = false;
  };

  void registerActions();
  void watchEvents();
  void startFlushTimer();

  using EventWatcher =
      std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>;
  template <typename CommitEvent>
  EventWatcher watchCommits(fcitx::EventType type);

  bool shouldCount(fcitx::InputContext &inputContext);
  void record(fcitx::InputContext &inputContext, std::string_view text);
  void identifyFocused();
  void flush();
  void addStatusActions(fcitx::InputContext *inputContext);

  fcitx::Instance *instance_;
  Settings settings_;
  TextCounter textCounter_;
  fcitx::FactoryFor<WordState> wordStates_;
  DatabaseManager database_;
  GameInputFilter gameFilter_;
  fcitx::SimpleAction action_;
  fcitx::SimpleAction pauseAction_;
  bool paused_ = false;
  std::unique_ptr<fcitx::EventSourceTime> flushTimer_;
  std::array<EventWatcher, 6> watchers_;
  DBusService dbusService_{database_};
};

}

#endif
