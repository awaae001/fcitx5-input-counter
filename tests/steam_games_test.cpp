// SPDX-License-Identifier: MIT

//! Exercises Steam game detection and input exclusion.

#include "core/steam_games.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

#include "test_support.h"

namespace {

using namespace std::string_view_literals;
using inputcounter::ProgramNames;
using inputcounter::RunningSteamGames;
using inputcounter::runningSteamGames;
using inputcounter::shouldExcludeGameInput;
using inputcounter::steamGameName;
using inputcounter::steamIdFromEnvironment;
using inputcounter::test::require;
using inputcounter::test::TemporaryDirectory;

constexpr auto kGameEnvironment =
    "X=abc\0SteamAppId=413150\0SteamGameId=999\0"sv;

void writeFile(const std::filesystem::path &path, std::string_view content) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream(path, std::ios::binary) << content;
}

void detects_id_in_environment() {
  require(steamIdFromEnvironment(kGameEnvironment) == "413150",
          "AppID detection failed");
  require(steamIdFromEnvironment("SteamGameId=413150\0"sv) == "413150",
          "GameID fallback failed");
  require(!steamIdFromEnvironment("SteamAppId=0\0SteamGameId=../../bad\0"sv),
          "invalid AppID accepted");
  require(!steamIdFromEnvironment("SteamAppId=413150"),
          "truncated environment accepted");
}

void excludes_only_running_games() {
  const ProgramNames programs{"StardewModdingAPI"};
  require(
      shouldExcludeGameInput("StardewModdingAPI", programs, true, true, true),
      "game input not excluded");
  require(
      !shouldExcludeGameInput("StardewModdingAPI", programs, true, false, true),
      "stopped game excluded input");
  require(!shouldExcludeGameInput("zen-browser", programs, true, true, true),
          "chat input excluded while game was running");
  require(!shouldExcludeGameInput("StardewModdingAPI-helper", programs, true,
                                  true, true),
          "program matched by substring");
  require(shouldExcludeGameInput("", programs, true, true, true),
          "unknown program fallback failed");
  require(!shouldExcludeGameInput("", programs, true, true, false),
          "disabled fallback still filtered");
  require(!shouldExcludeGameInput("", programs, true, false, true),
          "unknown program filtered without game");
  require(
      !shouldExcludeGameInput("StardewModdingAPI", programs, false, true, true),
      "master switch ignored");
}

void collects_programs_of_every_process() {
  const TemporaryDirectory proc;
  writeFile(proc.path() / "123/environ", kGameEnvironment);
  writeFile(proc.path() / "123/comm", "StardewValley\n");
  writeFile(proc.path() / "123/cmdline",
            "/games/StardewValley\0--launch-option\0"sv);
  std::filesystem::create_symlink("/games/runtime/mono",
                                  proc.path() / "123/exe");
  writeFile(proc.path() / "124/environ", kGameEnvironment);
  writeFile(proc.path() / "124/comm", "StardewModdingAPI\n");
  writeFile(proc.path() / "125/environ", "X=abc\0"sv);
  writeFile(proc.path() / "125/comm", "zen-browser\n");
  writeFile(proc.path() / "126/environ", kGameEnvironment);
  writeFile(proc.path() / "126/comm", "Web Content\n");

  require(runningSteamGames(proc.path()) ==
              RunningSteamGames{
                  {"413150", {"StardewModdingAPI", "StardewValley", "mono"}}},
          "game processes were not collected");
  require(runningSteamGames(proc.path() / "missing").empty(),
          "unavailable proc should return empty");
}

void reads_name_from_configured_library() {
  const TemporaryDirectory home;
  const auto library = home.path() / "games";
  ::setenv("HOME", home.path().c_str(), 1);
  ::setenv("XDG_DATA_HOME", (home.path() / "data").c_str(), 1);
  writeFile(home.path() / ".local/share/Steam/steamapps/libraryfolders.vdf",
            "\"libraryfolders\"\n{\n\t\"1\"\n\t{\n\t\t\"path\"\t\t\"" +
                library.string() + "\"\n\t\t\"label\"\t\t\"\"\n\t}\n}\n");
  writeFile(library / "steamapps/appmanifest_413150.acf",
            "\"AppState\"\n{\n\t\"appid\"\t\t\"413150\"\n"
            "\t\"name\"\t\t\"Stardew Valley\"\n}\n");

  require(steamGameName("413150") == "Stardew Valley",
          "name was not found in the configured library");
  require(steamGameName("1").empty(), "unknown game had a name");
}

} // namespace

int main() {
  detects_id_in_environment();
  excludes_only_running_games();
  collects_programs_of_every_process();
  reads_name_from_configured_library();
}
