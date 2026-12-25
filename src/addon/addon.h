// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_ADDON_H
#define FCITX5_INPUT_COUNTER_ADDON_H

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <string_view>

#include <fcitx-utils/eventloopinterface.h>
#include <fcitx-utils/handlertable.h>
#include <fcitx/action.h>
#include <fcitx/addoninstance.h>
#include <fcitx/instance.h>

#include "addon/settings.h"
#include "addon/steam_game_registry.h"
#include "core/steam_games.h"
#include "core/text_counter.h"

namespace fcitx {
class AddonManager;
}

namespace inputcounter {

class DatabaseManager;
class DBusService;
class StatisticsBackend;

class Addon final : public fcitx::AddonInstance {
public:
  explicit Addon(fcitx::AddonManager *manager);
  ~Addon() override;

  void reloadConfig() override;
  const fcitx::Configuration *getConfig() const override { return &settings_; }
  void setConfig(const fcitx::RawConfig &config) override;

private:
  using EventWatcher =
      std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>;
  using Timer = std::unique_ptr<fcitx::EventSourceTime>;

  Timer repeat(std::uint64_t intervalUsec, std::uint64_t accuracyUsec,
               void (Addon::*task)());
  template <typename CommitEvent>
  EventWatcher watchCommits(fcitx::EventType type);

  void count(fcitx::InputContext *inputContext, std::string_view text);
  void refreshSteamGames();
  void notifySteamGameStarted(const std::string &id, const std::string &name);
  void promptForSteamGame(const std::string &id, const std::string &name);
  void decideSteamGame(const std::string &id, SteamGameDecision decision);
  bool excludeGameInput(fcitx::InputContext *inputContext) const;
  void flush();
  void addStatusActions(fcitx::InputContext *inputContext);

  fcitx::Instance *instance_;
  Settings settings_;
  SteamGameRegistry steamGames_;
  TextCounter textCounter_;
  bool steamGameRunning_ = false;
  std::map<std::string, std::string> detectedSteamGames_;
  ProgramNames gamePrograms_;
  std::map<std::string, std::uint32_t> gamePrompts_;
  std::shared_ptr<bool> notificationCallbacksAlive_ =
      std::make_shared<bool>(true);
  fcitx::AddonInstance *notifications_ = nullptr;
  std::unique_ptr<DatabaseManager> database_;
  std::unique_ptr<StatisticsBackend> statistics_;
  fcitx::SimpleAction action_;
  fcitx::SimpleAction pauseAction_;
  bool paused_ = false;
  Timer flushTimer_;
  Timer gamePollTimer_;
  std::array<EventWatcher, 4> watchers_;
  std::unique_ptr<DBusService> dbusService_;
};

}

#endif
