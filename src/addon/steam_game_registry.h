// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STEAM_GAME_REGISTRY_H
#define FCITX5_INPUT_COUNTER_STEAM_GAME_REGISTRY_H

#include <string>

#include <fcitx-config/rawconfig.h>

#include "core/steam_games.h"

namespace inputcounter {

enum class SteamGameDecision {
  Undecided,
  Confirmed,
  Ignored,
};

class SteamGameRegistry final {
public:
  void reload();
  void save() const;

  bool update(const std::string &id, const std::string &name,
              const ProgramNames &programs);

  std::string name(const std::string &id) const;

  SteamGameDecision decision(const std::string &id) const;
  void setDecision(const std::string &id, SteamGameDecision decision);

private:
  bool setValue(const std::string &id, const char *key,
                const std::string &value);
  bool flag(const std::string &id, const char *key) const;

  fcitx::RawConfig games_;
};

}

#endif
