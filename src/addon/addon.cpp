// SPDX-License-Identifier: MIT

#include "addon/addon.h"

#include <cstdint>
#include <ctime>
#include <exception>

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

#include "common/dbus_protocol.h"

namespace inputcounter {

namespace {

constexpr std::uint64_t kFlushIntervalUsec = 60 * 1000 * 1000;

}

Addon::Addon(fcitx::AddonManager *manager)
    : instance_(manager->instance()),
      wordStates_([](fcitx::InputContext &) { return new WordState; }),
      gameFilter_(instance_->inputContextManager(), database_,
                  *manager->addon("notifications", true)) {
  settings_.reload();
  instance_->inputContextManager().registerProperty("inputCounterWord",
                                                    &wordStates_);
  manager->addon("dbus")->call<fcitx::IDBusModule::bus>()->addObjectVTable(
      dbus::kPath, dbus::kInterface, dbusService_);

  registerActions();
  watchEvents();
  identifyFocused();
  startFlushTimer();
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

void Addon::registerActions() {
  action_.setIcon("view-statistics");
  action_.setShortText(_("Input Counter"));
  action_.setLongText(_("Counts how many characters you type by hour."));
  action_.connect<fcitx::SimpleAction::Activated>([](fcitx::InputContext *) {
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
}

void Addon::watchEvents() {
  using fcitx::EventType;
  using fcitx::EventWatcherPhase;
  watchers_ = {
      instance_->watchEvent(
          EventType::InputContextCreated, EventWatcherPhase::Default,
          [this](fcitx::Event &event) {
            addStatusActions(
                static_cast<fcitx::InputContextEvent &>(event).inputContext());
          }),
      instance_->watchEvent(
          EventType::InputContextFocusIn, EventWatcherPhase::Default,
          [this](fcitx::Event &event) {
            if (*settings_.steamGameExclusion) {
              auto &focus = static_cast<fcitx::InputContextEvent &>(event);
              gameFilter_.identify(*focus.inputContext());
            }
          }),
      watchCommits<fcitx::CommitStringEvent>(
          EventType::InputContextCommitString),
      watchCommits<fcitx::CommitStringWithCursorEvent>(
          EventType::InputContextCommitStringWithCursor),
      instance_->watchEvent(
          EventType::InputContextKeyEvent, EventWatcherPhase::PreInputMethod,
          [this](fcitx::Event &event) {
            const auto &key = static_cast<fcitx::KeyEvent &>(event);
            if (!key.isRelease() && shouldCount(*key.inputContext())) {
              database_.recordKeyPress(std::time(nullptr));
            }
          }),
      instance_->watchEvent(
          EventType::InputContextKeyEvent, EventWatcherPhase::PostInputMethod,
          [this](fcitx::Event &event) {
            const auto &key = static_cast<fcitx::KeyEvent &>(event);
            if (!key.isRelease() && !key.filtered()) {
              record(*key.inputContext(), textFromKey(key.key()));
            }
          }),
  };
}

void Addon::startFlushTimer() {
  flushTimer_ = instance_->eventLoop().addTimeEvent(
      CLOCK_MONOTONIC, fcitx::now(CLOCK_MONOTONIC) + kFlushIntervalUsec,
      kFlushIntervalUsec, [this](fcitx::EventSourceTime *timer, std::uint64_t) {
        flush();
        timer->setNextInterval(kFlushIntervalUsec);
        timer->setOneShot();
        return true;
      });
}

template <typename CommitEvent>
Addon::EventWatcher Addon::watchCommits(fcitx::EventType type) {
  return instance_->watchEvent(
      type, fcitx::EventWatcherPhase::Default, [this](fcitx::Event &event) {
        const auto &commit = static_cast<CommitEvent &>(event);
        record(*commit.inputContext(), commit.text());
      });
}

bool Addon::shouldCount(fcitx::InputContext &inputContext) {
  return !paused_ && (!*settings_.steamGameExclusion ||
                      !gameFilter_.excludes(inputContext));
}

void Addon::record(fcitx::InputContext &inputContext, std::string_view text) {
  const auto count =
      textCounter_.count(text, inputContext.propertyFor(&wordStates_)->inWord);
  if (count > 0 && shouldCount(inputContext)) {
    database_.recordChars(std::time(nullptr), count);
  }
}

void Addon::identifyFocused() {
  if (!*settings_.steamGameExclusion) {
    return;
  }
  instance_->inputContextManager().foreach (
      [this](fcitx::InputContext *inputContext) {
        if (inputContext->hasFocus()) {
          gameFilter_.identify(*inputContext);
        }
        return true;
      });
}

void Addon::flush() {
  try {
    database_.flush();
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
