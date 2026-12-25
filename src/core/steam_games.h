// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STEAM_GAMES_H
#define FCITX5_INPUT_COUNTER_STEAM_GAMES_H

#include <filesystem>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace inputcounter {

std::optional<std::string> steamIdFromEnvironment(std::string_view environment);

/// Finds the Steam games that own a running process of this name. Child
/// processes inherit the game's environment, so they are found as well. Only
/// the environment of processes with a matching name is read.
std::set<std::string>
steamIdsForProgram(std::string_view program,
                   const std::filesystem::path &proc = "/proc");

std::string steamGameName(const std::string &id);

}

#endif
