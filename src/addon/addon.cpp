// SPDX-License-Identifier: MIT

#include "addon/addon.h"

#include <ctime>
#include <exception>
#include <utility>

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

#include "addon/dbus_service.h"
#include "addon/game_input_filter.h"
#include "common/dbus_protocol.h"
#include "core/database_manager.h"
#include "core/statistics_backend.h"

namespace inputcounter {

namespace {

constexpr std::uint64_t kFlushIntervalUsec = 60 * 1000 * 1000;

}

Addon::Addon(fcitx::AddonManager *manager)
    : instance_(manager->instance()),
      database_(std::make_unique<DatabaseManager>()),
      statistics_(std::make_unique<StatisticsBackend>(*database_)),
      dbusService_(std::make_unique<DBusService>(*statistics_, *database_)) {
  settings_.reload();
  gameFilter_ = std::make_unique<GameInputFilter>(
      instance_->inputContextManager(), *database_,
      *manager->addon("notifications", true));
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
      instance_->watchEvent(fcitx::EventType::InputContextFocusIn,
                            fcitx::EventWatcherPhase::Default,
                            [this](fcitx::Event &event) {
                              if (*settings_.steamGameExclusion) {
                                gameFilter_->identify(
                                    *static_cast<fcitx::InputContextEvent &>(
                                         event)
                                         .inputContext());
                              }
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

  identifyFocused();
  flushTimer_ = repeat(kFlushIntervalUsec, kFlushIntervalUsec, &Addon::flush);
}

Addon::~Addon() { flush(); }

void Addon::reloadConfig() {
  settings_.reload();
  identifyFocused();
}

void Addon::setConfig(const fcitx::RawConfig &config) {
  settings_.set(config);
  identifyFocused();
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
  if (paused_ || text.empty() ||
      (*settings_.steamGameExclusion && gameFilter_->excludes(*inputContext))) {
    return;
  }
  database_->recordChars(std::time(nullptr), textCounter_.count(text));
}

void Addon::identifyFocused() {
  if (!*settings_.steamGameExclusion) {
    return;
  }
  instance_->inputContextManager().foreach (
      [this](fcitx::InputContext *inputContext) {
        if (inputContext->hasFocus()) {
          gameFilter_->identify(*inputContext);
        }
        return true;
      });
}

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

}
