// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_STEAM_H
#define FCITX5_INPUT_COUNTER_IC_STEAM_H

#include <filesystem>
#include <map>
#include <string>
#include <string_view>

namespace inputcounter {
/// Steam ID to install directory name, which is empty if Steam did not set it.
using SteamGames = std::map<std::string, std::string>;

SteamGames steamGamesForProgram(std::string_view program,
                                const std::filesystem::path &proc = "/proc");

}

#endif
