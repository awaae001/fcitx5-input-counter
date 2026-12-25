// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STEAM_GAMES_H
#define FCITX5_INPUT_COUNTER_STEAM_GAMES_H

//! Detects locally running Steam games and matches input against them.
//!
//! This is best-effort presence detection, not Steam's network/focus status.

#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>

namespace inputcounter {

/// Executable names, searchable by string_view without allocating.
using ProgramNames = std::set<std::string, std::less<>>;

/// Executable names of every running game, keyed by Steam AppID.
using RunningSteamGames = std::map<std::string, ProgramNames>;

/// Returns the AppID in a NUL-separated process environment, if it has one.
///
/// An unterminated last entry is ignored because it may have been truncated.
std::optional<std::string> steamIdFromEnvironment(std::string_view environment);

/// Scans the current user's processes for running Steam games.
RunningSteamGames
runningSteamGames(const std::filesystem::path &proc = "/proc");

/// Reads a game's display name from the local Steam libraries.
///
/// Returns an empty string when no library has a manifest for id.
std::string steamGameName(const std::string &id);

/// Decides whether input from program belongs to a running game.
bool shouldExcludeGameInput(std::string_view program,
                            const ProgramNames &gamePrograms, bool enabled,
                            bool running, bool unknownFallback);

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_STEAM_GAMES_H
