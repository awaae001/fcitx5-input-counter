// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STEAM_GAMES_H
#define FCITX5_INPUT_COUNTER_STEAM_GAMES_H

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace inputcounter {

using ProgramNames = std::set<std::string, std::less<>>;

using RunningSteamGames = std::map<std::string, ProgramNames>;

std::optional<std::string> steamIdFromEnvironment(std::string_view environment);

RunningSteamGames
runningSteamGames(const std::filesystem::path &proc = "/proc");

std::string steamGameName(const std::string &id);

bool shouldExcludeGameInput(std::string_view program,
                            const ProgramNames &gamePrograms, bool enabled,
                            bool running, bool unknownFallback);

}

#endif
