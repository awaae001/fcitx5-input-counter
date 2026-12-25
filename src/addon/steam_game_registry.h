// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STEAM_GAME_REGISTRY_H
#define FCITX5_INPUT_COUNTER_STEAM_GAME_REGISTRY_H

//! Remembers detected Steam apps and whether the user considers them games.

#include <string>

#include <fcitx-config/rawconfig.h>

#include "core/steam_games.h"

namespace inputcounter {

/// The user's answer to whether a detected Steam app is a game.
enum class SteamGameDecision {
  Undecided,
  Confirmed,
  Ignored,
};

/// Registry of detected Steam apps, stored apart from the addon settings.
class SteamGameRegistry final {
public:
  /// Replaces the in-memory registry with the stored one.
  void reload();
  void save() const;

  /// Records a detected app, returning whether the registry changed.
  ///
  /// An empty name keeps the stored one.
  bool update(const std::string &id, const std::string &name,
              const ProgramNames &programs);

  /// Returns the stored display name, or an empty string.
  std::string name(const std::string &id) const;

  SteamGameDecision decision(const std::string &id) const;
  void setDecision(const std::string &id, SteamGameDecision decision);

private:
  /// Stores one value, returning whether it changed.
  bool setValue(const std::string &id, const char *key,
                const std::string &value);
  bool flag(const std::string &id, const char *key) const;

  fcitx::RawConfig games_;
};

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_STEAM_GAME_REGISTRY_H
