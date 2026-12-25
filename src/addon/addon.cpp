// SPDX-License-Identifier: MIT

//! Adapts Fcitx events to counting, persistence, and presentation components.

#include "addon/addon.h"

#include <ctime>
#include <exception>
#include <utility>
#include <vector>

#include <fcitx-utils/dbus/bus.h>
#include <fcitx-utils/event.h>
#include <fcitx-utils/i18n.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/log.h>
#include <fcitx-utils/misc.h>
#include <fcitx/addonmanager.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/statusarea.h>
#include <fcitx/userinterfacemanager.h>

#include <dbus_public.h>
#include <notifications_public.h>

#include "addon/dbus_service.h"
#include "common/dbus_protocol.h"
#include "core/database_manager.h"
#include "core/statistics_backend.h"

namespace inputcounter {

namespace {

/// How often pending counts are written to the database, in microseconds.
constexpr std::uint64_t kFlushIntervalUsec = 60 * 1000 * 1000;
/// How often running Steam games are detected, in microseconds.
constexpr std::uint64_t kGamePollIntervalUsec = 3 * 1000 * 1000;

std::string displayName(const std::string &id, const std::string &name) {
  return name.empty() ? "Steam App " + id : name;
}

} // namespace

Addon::Addon(fcitx::AddonManager *manager)
    : instance_(manager->instance()),
      database_(std::make_unique<DatabaseManager>()),
      statistics_(std::make_unique<StatisticsBackend>(*database_)),
      dbusService_(std::make_unique<DBusService>(*statistics_)) {
  settings_.reload();
  steamGames_.reload();
  notifications_ = manager->addon("notifications", true);
  manager->addon("dbus")->call<fcitx::IDBusModule::bus>()->addObjectVTable(
      dbus::kPath, dbus::kInterface, *dbusService_);

  action_.setIcon("view-statistics");
  action_.setShortText(_("Input Counter"));
  action_.setLongText(_("Committed graphemes are counted by hour and stored "
                        "locally; no text is retained."));
  action_.connect<fcitx::SimpleAction::Activated>(
      [this](fcitx::InputContext *) {
        flush();
        fcitx::startProcess({INPUT_COUNTER_VIEWER_PATH});
      });

  auto &uiManager = instance_->userInterfaceManager();
  action_.registerAction("inputcounter", &uiManager);

  pauseAction_.setIcon("media-playback-pause");
  pauseAction_.setShortText(_("Pause counting"));
  pauseAction_.setLongText(
      _("Temporarily stop counting input; the pause state is kept in memory "
        "only and resets when Fcitx restarts."));
  pauseAction_.connect<fcitx::SimpleAction::Activated>(
      [this](fcitx::InputContext *) {
        paused_ = !paused_;
        pauseAction_.setIcon(paused_ ? "media-playback-start"
                                     : "media-playback-pause");
        pauseAction_.setShortText(paused_ ? _("Resume counting")
                                          : _("Pause counting"));
      });
  pauseAction_.registerAction("inputcounter-pause", &uiManager);

  instance_->inputContextManager().foreach (
      [this](fcitx::InputContext *inputContext) {
        addStatusActions(inputContext);
        return true;
      });

  watchers_ = {
      instance_->watchEvent(
          fcitx::EventType::InputContextCreated,
          fcitx::EventWatcherPhase::Default,
          [this](fcitx::Event &event) {
            addStatusActions(
                static_cast<fcitx::InputContextEvent &>(event).inputContext());
          }),
      watchCommits<fcitx::CommitStringEvent>(
          fcitx::EventType::InputContextCommitString),
      watchCommits<fcitx::CommitStringWithCursorEvent>(
          fcitx::EventType::InputContextCommitStringWithCursor),
      instance_->watchEvent(fcitx::EventType::InputContextKeyEvent,
                            fcitx::EventWatcherPhase::PostInputMethod,
                            [this](fcitx::Event &event) {
                              const auto &keyEvent =
                                  static_cast<fcitx::KeyEvent &>(event);
                              if (keyEvent.isRelease() || keyEvent.filtered()) {
                                return;
                              }
                              if (const auto text =
                                      TextCounter::textForKey(keyEvent.key())) {
                                count(keyEvent.inputContext(), *text);
                              }
                            }),
  };

  refreshSteamGames();
  gamePollTimer_ = repeat(kGamePollIntervalUsec, 0, &Addon::refreshSteamGames);
  flushTimer_ = repeat(kFlushIntervalUsec, kFlushIntervalUsec, &Addon::flush);
}

Addon::~Addon() {
  *notificationCallbacksAlive_ = false;
  for (const auto &[id, notification] : gamePrompts_) {
    notifications_->call<fcitx::INotifications::closeNotification>(
        notification);
  }
  flush();
}

void Addon::reloadConfig() {
  settings_.reload();
  steamGames_.reload();
  refreshSteamGames();
}

void Addon::setConfig(const fcitx::RawConfig &config) {
  settings_.set(config);
  steamGames_.reload();
  refreshSteamGames();
}

Addon::Timer Addon::repeat(std::uint64_t intervalUsec,
                           std::uint64_t accuracyUsec, void (Addon::*task)()) {
  return instance_->eventLoop().addTimeEvent(
      CLOCK_MONOTONIC, fcitx::now(CLOCK_MONOTONIC) + intervalUsec, accuracyUsec,
      [this, intervalUsec, task](fcitx::EventSourceTime *timer, std::uint64_t) {
        (this->*task)();
        // sd-event time sources are one-shot; re-arm after each fire.
        timer->setNextInterval(intervalUsec);
        timer->setOneShot();
        return true;
      });
}

template <typename CommitEvent>
Addon::EventWatcher Addon::watchCommits(fcitx::EventType type) {
  return instance_->watchEvent(
      type, fcitx::EventWatcherPhase::Default, [this](fcitx::Event &event) {
        const auto &commit = static_cast<CommitEvent &>(event);
        count(commit.inputContext(), commit.text());
      });
}

void Addon::count(fcitx::InputContext *inputContext, std::string_view text) {
  if (paused_ || text.empty() || excludeGameInput(inputContext)) {
    return;
  }
  database_->recordChars(std::time(nullptr), textCounter_.count(text));
}

void Addon::refreshSteamGames() {
  std::map<std::string, std::string> detected;
  ProgramNames gamePrograms;
  bool gameRunning = false;
  bool registryChanged = false;
  for (const auto &[id, programs] : runningSteamGames()) {
    // Resolving a name reads Steam's library files, so do it once per launch.
    const auto known = detectedSteamGames_.find(id);
    const auto isNew = known == detectedSteamGames_.end();
    const auto &name =
        detected.emplace(id, isNew ? steamGameName(id) : known->second)
            .first->second;
    if (isNew) {
      notifySteamGameStarted(id, name);
    }
    registryChanged |= steamGames_.update(id, name, programs);

    if (!*settings_.steamGameExclusion) {
      continue;
    }
    switch (steamGames_.decision(id)) {
    case SteamGameDecision::Confirmed:
      gameRunning = true;
      gamePrograms.insert(programs.begin(), programs.end());
      break;
    case SteamGameDecision::Undecided:
      promptForSteamGame(id, steamGames_.name(id));
      break;
    case SteamGameDecision::Ignored:
      break;
    }
  }
  detectedSteamGames_ = std::move(detected);
  steamGameRunning_ = gameRunning;
  gamePrograms_ = std::move(gamePrograms);
  if (registryChanged) {
    steamGames_.save();
  }
}

void Addon::notifySteamGameStarted(const std::string &id,
                                   const std::string &name) {
  const auto body = _("Detected that {0} (AppID: {1}) has started.",
                      displayName(id, name), id);
  notifications_->call<fcitx::INotifications::sendNotification>(
      "Input Counter", 0, "fcitx5-input-counter", _("Game detected"), body,
      std::vector<std::string>{}, 5000, [](const std::string &) {},
      [](std::uint32_t) {});
}

void Addon::promptForSteamGame(const std::string &id, const std::string &name) {
  if (gamePrompts_.contains(id))
    return;
  const auto body = _("Steam detected {0} (AppID: {1}). Is it a game?",
                      displayName(id, name), id);
  const std::vector<std::string> actions{"yes", _("Yes, this is a game"), "no",
                                         _("No, ignore")};
  const auto alive = notificationCallbacksAlive_;
  gamePrompts_[id] =
      notifications_->call<fcitx::INotifications::sendNotification>(
          "Input Counter", 0, "fcitx5-input-counter", _("Is this a game?"),
          body, actions, 0,
          [this, alive, id](const std::string &action) {
            if (!*alive)
              return;
            if (action == "yes")
              decideSteamGame(id, SteamGameDecision::Confirmed);
            else if (action == "no")
              decideSteamGame(id, SteamGameDecision::Ignored);
          },
          [this, alive, id](std::uint32_t) {
            if (*alive)
              gamePrompts_.erase(id);
          });
}

void Addon::decideSteamGame(const std::string &id, SteamGameDecision decision) {
  steamGames_.setDecision(id, decision);
  steamGames_.save();
  gamePrompts_.erase(id);
  refreshSteamGames();
}

bool Addon::excludeGameInput(fcitx::InputContext *inputContext) const {
  return shouldExcludeGameInput(
      inputContext->program(), gamePrograms_, *settings_.steamGameExclusion,
      steamGameRunning_, *settings_.steamUnknownProgramFallback);
}

/// Persistence failures must never take down Fcitx; keep counts pending.
void Addon::flush() {
  try {
    database_->flush();
  } catch (const std::exception &error) {
    FCITX_WARN() << "inputcounter failed to persist statistics: "
                 << error.what();
  }
}

void Addon::addStatusActions(fcitx::InputContext *inputContext) {
  auto &statusArea = inputContext->statusArea();
  statusArea.addAction(fcitx::StatusGroup::AfterInputMethod, &action_);
  statusArea.addAction(fcitx::StatusGroup::AfterInputMethod, &pauseAction_);
}

} // namespace inputcounter
