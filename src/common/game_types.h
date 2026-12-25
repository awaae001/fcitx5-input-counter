// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_GAME_TYPES_H
#define FCITX5_INPUT_COUNTER_GAME_TYPES_H

#include <functional>
#include <map>
#include <string>

namespace inputcounter {

struct GameRecord final {
  std::string name;
  bool isGame;
};

/// The user's decisions, keyed by Steam AppID.
using GameRecords = std::map<std::string, GameRecord, std::less<>>;

}

#endif
