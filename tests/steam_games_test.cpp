// SPDX-License-Identifier: MIT

#include "addon/core/ic_steam.h"

#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <string_view>

#include "test_support.h"

namespace {

using namespace std::string_view_literals;
using inputcounter::steamGameName;
using inputcounter::steamIdsForProgram;
using inputcounter::test::require;
using inputcounter::test::TemporaryDirectory;

constexpr auto kGameEnvironment =
    "X=abc\0SteamAppId=413150\0SteamGameId=999\0"sv;

void writeFile(const std::filesystem::path &path, std::string_view content) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << content;
}

void detects_id_in_environment() {
  const TemporaryDirectory proc;
  using Ids = std::set<std::string>;
  writeFile(proc.path() / "123/comm", "game\n");
  const auto idsIn = [&proc](std::string_view environment) {
    writeFile(proc.path() / "123/environ", environment);
    return steamIdsForProgram("game", proc.path());
  };

  require(idsIn(kGameEnvironment) == Ids{"413150"}, "AppID detection failed");
  require(idsIn("SteamGameId=413150\0"sv) == Ids{"413150"},
          "GameID fallback failed");
  require(idsIn("SteamAppId=0\0SteamGameId=../../bad\0"sv).empty(),
          "invalid AppID accepted");
  require(idsIn("SteamAppId=413150").empty(), "truncated environment accepted");
}

void finds_games_by_program_name() {
  const TemporaryDirectory proc;
  using Ids = std::set<std::string>;
  const auto find = [&proc](std::string_view program) {
    return steamIdsForProgram(program, proc.path());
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
  writeFile(proc.path() / "126/environ", "X=abc\0"sv);
  writeFile(proc.path() / "126/comm", "zen\n");

  require(find("mono") == Ids{"413150"}, "executable was not matched");
  require(find("StardewValley") == Ids{"413150"}, "comm was not matched");
  require(find("Stardew Valley.exe") == Ids{"413150"},
          "command name with a space was not matched");
  require(find("xterm") == Ids{"365450", "413150"},
          "child processes were not matched");
  require(find("zen").empty(), "ordinary program matched a game");
  require(find("Stardew").empty(), "program matched by substring");
  require(find("").empty(), "empty name matched a process");
  require(steamIdsForProgram("mono", proc.path() / "missing").empty(),
          "unavailable proc should return empty");
}

void reads_name_from_configured_library() {
  const TemporaryDirectory home;
  const auto library = home.path() / "games";
  ::setenv("HOME", home.path().c_str(), 1);
  ::setenv("XDG_DATA_HOME", (home.path() / "data").c_str(), 1);
  writeFile(home.path() / ".local/share/Steam/steamapps/libraryfolders.vdf",
            R"("libraryfolders" { "0" { "path" ")" + home.path().string() +
                R"(/missing" } "1" { "path" ")" + library.string() +
                R"(" } })");
  writeFile(library / "steamapps/appmanifest_413150.acf", R"("AppState" {
    "appid" "413150"
    "name" ""
    "name" "Stardew Valley"
    "name" "Another name"
  })");

  require(steamGameName("413150") == "Stardew Valley",
          "name was not found in the configured library");
  require(steamGameName("1").empty(), "unknown game had a name");
}

}

int main() {
  detects_id_in_environment();
  finds_games_by_program_name();
  reads_name_from_configured_library();
}
