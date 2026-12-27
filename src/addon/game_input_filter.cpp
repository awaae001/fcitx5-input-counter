// SPDX-License-Identifier: MIT

#include "addon/game_input_filter.h"

#include <exception>
#include <utility>

#include <fcitx-utils/i18n.h>
#include <fcitx-utils/log.h>
#include <fcitx/inputcontext.h>

#include <notifications_public.h>

#include "addon/core/ic_dbmanager.h"
#include "addon/core/ic_steam.h"

namespace inputcounter {

GameInputFilter::GameInputFilter(fcitx::InputContextManager &inputContexts,
                                 DatabaseManager &database,
                                 fcitx::AddonInstance &notifications)
    : database_(database), notifications_(notifications),
      states_([](fcitx::InputContext &) { return new ContextState; }) {
  inputContexts.registerProperty("inputCounterGame", &states_);
}

GameInputFilter::~GameInputFilter() {
  for (const auto question : questions_) {
    notifications_.call<fcitx::INotifications::closeNotification>(question);
  }
}

void GameInputFilter::identify(fcitx::InputContext &inputContext) {
  inputContext.propertyFor(&states_)->steamIds =
      steamIdsForProgram(inputContext.program());
}

bool GameInputFilter::excludes(fcitx::InputContext &inputContext) {
  const auto &state = *inputContext.propertyFor(&states_);
  if (inputContext.program().empty()) {
    if (!state.asked) {
      askAboutUnknownProgram(inputContext);
    }
    return state.isGame.value_or(false);
  }

  const auto &games = database_.games();
  for (const auto &id : state.steamIds) {
    if (const auto game = games.find(id);
        game != games.end() && game->second.isGame) {
      return true;
    }
  }
  for (const auto &id : state.steamIds) {
    if (!games.contains(id)) {
      askAboutGame(id);
    }
  }
  return false;
}

void GameInputFilter::askAboutGame(const std::string &id) {
  if (!askedGames_.insert(id).second) {
    return;
  }
  const auto name = steamGameName(id);
  ask("fcitx5-input-counter", _("Is this a game?"),
      _("Steam started {0} (AppID: {1}). Is it a game?",
        name.empty() ? "Steam App " + id : name, id),
      _("Yes, this is a game"), _("No, count it"),
      [this, id, name](bool isGame) {
        try {
          database_.setGame(id, {name, isGame});
          // Forgetting the game in the viewer should make it ask again.
          askedGames_.erase(id);
        } catch (const std::exception &error) {
          FCITX_WARN() << "inputcounter failed to save game " << id << ": "
                       << error.what();
        }
      });
}

void GameInputFilter::askAboutUnknownProgram(
    fcitx::InputContext &inputContext) {
  inputContext.propertyFor(&states_)->asked = true;
  FCITX_WARN() << "inputcounter cannot identify the program of an input "
                  "context from "
               << inputContext.frontendName();
  ask("dialog-error", _("Unknown program"),
      _("The input context cannot tell whether this is your game."),
      _("Yes, a game"), _("My work!"),
      [this, context = inputContext.watch()](bool isGame) {
        if (auto *inputContext = context.get()) {
          inputContext->propertyFor(&states_)->isGame = isGame;
        }
      });
}

void GameInputFilter::ask(const std::string &icon, const std::string &summary,
                          const std::string &body, const std::string &gameLabel,
                          const std::string &otherLabel,
                          std::function<void(bool)> answer) {
  questions_.push_back(
      notifications_.call<fcitx::INotifications::sendNotification>(
          "Input Counter", 0, icon, summary, body,
          std::vector<std::string>{"other", otherLabel, "game", gameLabel}, 0,
          [alive = std::weak_ptr(alive_),
           answer = std::move(answer)](const std::string &action) {
            if (!alive.expired() && (action == "game" || action == "other")) {
              answer(action == "game");
            }
          },
          [](std::uint32_t) {}));
}

}
