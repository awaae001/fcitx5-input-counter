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

  /// Reads /proc on the first call for a context; later calls stay in memory.
  bool excludes(fcitx::InputContext &inputContext);

private:
  struct ContextState final : public fcitx::InputContextProperty {
    // Unset until the first counted input. A context never changes program, and
    // a process keeps the environment it was started with.
    std::optional<std::set<std::string>> steamIds;
    // No value until we ask; count input while the answer is pending.
    std::optional<bool> isGame;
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
