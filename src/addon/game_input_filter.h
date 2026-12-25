// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_GAME_INPUT_FILTER_H
#define FCITX5_INPUT_COUNTER_GAME_INPUT_FILTER_H

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <fcitx/addoninstance.h>
#include <fcitx/inputcontextmanager.h>
#include <fcitx/inputcontextproperty.h>

namespace fcitx {
class InputContext;
}

namespace inputcounter {

class DatabaseManager;

/// Decides whether an input context belongs to a game, asking the user when
/// that is not known yet.
class GameInputFilter final {
public:
  GameInputFilter(fcitx::InputContextManager &inputContexts,
                  DatabaseManager &database,
                  fcitx::AddonInstance &notifications);
  ~GameInputFilter();

  /// Looks up the Steam games behind the context's program. Reads /proc, so
  /// call it when focus changes rather than for every key.
  void identify(fcitx::InputContext &inputContext);

  bool excludes(fcitx::InputContext &inputContext);

private:
  struct ContextState final : public fcitx::InputContextProperty {
    std::set<std::string> steamIds;
    // Only used for contexts without a program name: there is nothing to
    // remember them by, so the answer lives as long as the context.
    std::optional<bool> isGame;
    bool asked = false;
  };

  void askAboutGame(const std::string &id);
  void askAboutUnknownProgram(fcitx::InputContext &inputContext);
  void ask(const std::string &icon, const std::string &summary,
           const std::string &body, const std::string &gameLabel,
           const std::string &otherLabel, std::function<void(bool)> answer);

  DatabaseManager &database_;
  fcitx::AddonInstance &notifications_;
  fcitx::FactoryFor<ContextState> states_;
  std::set<std::string> askedGames_;
  std::vector<std::uint32_t> questions_;
  std::shared_ptr<bool> alive_ = std::make_shared<bool>(true);
};

}

#endif
