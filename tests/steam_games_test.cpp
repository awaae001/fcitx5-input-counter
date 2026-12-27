// SPDX-License-Identifier: MIT

#include "addon/core/ic_steam.h"

#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

#include "test_support.h"

namespace {

using namespace std::string_view_literals;
using inputcounter::SteamGames;
using inputcounter::steamGamesForProgram;
using inputcounter::test::require;
using inputcounter::test::TemporaryDirectory;

constexpr auto kGameEnvironment =
    "X=abc\0SteamAppId=413150\0SteamGameId=999\0"
    "STEAM_COMPAT_INSTALL_PATH=/games/common/Stardew Valley\0"sv;

void writeFile(const std::filesystem::path &path, std::string_view content) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << content;
}

void detects_game_in_environment() {
  const TemporaryDirectory proc;
  writeFile(proc.path() / "123/comm", "game\n");
  const auto gamesIn = [&proc](std::string_view environment) {
    writeFile(proc.path() / "123/environ", environment);
    return steamGamesForProgram("game", proc.path());
  };

  require(gamesIn(kGameEnvironment) == SteamGames{{"413150", "Stardew Valley"}},
          "AppID or name detection failed");
  require(gamesIn("SteamGameId=413150\0"sv) == SteamGames{{"413150", ""}},
          "GameID fallback failed");
  require(gamesIn("SteamAppId=0\0SteamGameId=../../bad\0"sv).empty(),
          "invalid AppID accepted");
  require(gamesIn("SteamAppId=413150").empty(),
          "truncated environment accepted");
}

void finds_games_by_program_name() {
  const TemporaryDirectory proc;
  const auto find = [&proc](std::string_view program) {
    return steamGamesForProgram(program, proc.path());
  };
  writeFile(proc.path() / "123/environ", kGameEnvironment);
  writeFile(proc.path() / "123/comm", "StardewValley\n");
  writeFile(proc.path() / "123/cmdline",
            "/games/Stardew Valley.exe\0--launch-option\0"sv);
  std::filesystem::create_symlink("/games/runtime/mono",
                                  proc.path() / "123/exe");
  // A child process of the game, and the same program started by another one.
  writeFile(proc.path() / "124/environ", kGameEnvironment);
  writeFile(proc.path() / "124/comm", "xterm\n");
  writeFile(proc.path() / "125/environ", "SteamAppId=365450\0"sv);
  writeFile(proc.path() / "125/comm", "xterm\n");
  writeFile(proc.path() / "125/cmdline", "S:\\common\\My Game.exe\0"sv);
  writeFile(proc.path() / "126/environ", "X=abc\0"sv);
  writeFile(proc.path() / "126/comm", "zen\n");

  require(find("mono") == SteamGames{{"413150", "Stardew Valley"}},
          "executable was not matched");
  require(find("StardewValley") == SteamGames{{"413150", "Stardew Valley"}},
          "comm was not matched");
  require(find("Stardew Valley.exe") ==
              SteamGames{{"413150", "Stardew Valley"}},
          "command name with a space was not matched");
  require(find("xterm") ==
              SteamGames{{"365450", ""}, {"413150", "Stardew Valley"}},
          "child processes were not matched");
  require(find("my game.exe") == SteamGames{{"365450", ""}},
          "Wine's Wayland window name was not matched");
  require(find("zen").empty(), "ordinary program matched a game");
  require(find("Stardew").empty(), "program matched by substring");
  require(find("").empty(), "empty name matched a process");
  require(steamGamesForProgram("mono", proc.path() / "missing").empty(),
          "unavailable proc should return empty");
}

}

int main() {
  detects_game_in_environment();
  finds_games_by_program_name();
}
