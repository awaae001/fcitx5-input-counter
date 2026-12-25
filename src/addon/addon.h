// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_ADDON_H
#define FCITX5_INPUT_COUNTER_ADDON_H

//! Declares the Fcitx event adapter for input counting.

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

/// Counts text handled by Fcitx, persists hourly totals in SQLite, and
/// launches the statistics viewer from its status-area button.
class Addon final : public fcitx::AddonInstance {
public:
  /// Registers the counter with a live Fcitx instance.
  explicit Addon(fcitx::AddonManager *manager);
  ~Addon() override;

  /// Reloads addon settings.
  void reloadConfig() override;
  /// Returns the settings exposed through the Fcitx configuration UI.
  const fcitx::Configuration *getConfig() const override { return &settings_; }
  /// Applies and persists settings received from the Fcitx configuration UI.
  void setConfig(const fcitx::RawConfig &config) override;

private:
  using EventWatcher =
      std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>;
  using Timer = std::unique_ptr<fcitx::EventSourceTime>;

  /// Runs task on the event loop every intervalUsec.
  Timer repeat(std::uint64_t intervalUsec, std::uint64_t accuracyUsec,
               void (Addon::*task)());
  /// Counts the text of every commit event of the given type.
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
  /// Display names of the running Steam apps, keyed by AppID.
  std::map<std::string, std::string> detectedSteamGames_;
  /// Executable names of the running confirmed games.
  ProgramNames gamePrograms_;
  /// Notification ids of the unanswered prompts, keyed by AppID.
  std::map<std::string, std::uint32_t> gamePrompts_;
  std::shared_ptr<bool> notificationCallbacksAlive_ =
      std::make_shared<bool>(true);
  fcitx::AddonInstance *notifications_ = nullptr;
  std::unique_ptr<DatabaseManager> database_;
  std::unique_ptr<StatisticsBackend> statistics_;
  fcitx::SimpleAction action_;
  fcitx::SimpleAction pauseAction_;
  /// In-memory only: pauses counting until toggled off or Fcitx restarts.
  bool paused_ = false;
  Timer flushTimer_;
  Timer gamePollTimer_;
  std::array<EventWatcher, 4> watchers_;
  std::unique_ptr<DBusService> dbusService_;
};

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_ADDON_H
