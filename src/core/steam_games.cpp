// SPDX-License-Identifier: MIT

//! Implements Steam game detection from procfs and local Steam libraries.

#include "core/steam_games.h"

#include <algorithm>
#include <cstddef>
#include <system_error>
#include <utility>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

#include <fcitx-utils/charutils.h>
#include <fcitx-utils/environ.h>
#include <fcitx-utils/fs.h>
#include <fcitx-utils/standardpaths.h>
#include <fcitx-utils/stringutils.h>

namespace inputcounter {

namespace {

constexpr std::size_t kMaximumEnvironment = 64 * 1024;
constexpr std::size_t kMaximumManifest = 64 * 1024;
constexpr std::size_t kMaximumLibraryIndex = 1024 * 1024;

bool isValidId(std::string_view id) {
  return !id.empty() && id.size() <= 20 && id.front() != '0' &&
         std::all_of(id.begin(), id.end(), fcitx::charutils::isdigit);
}

/// Reads files into one reused buffer, truncating them to its capacity.
class BoundedReader final {
public:
  explicit BoundedReader(std::size_t capacity) : buffer_(capacity, '\0') {}

  /// Returns the file's leading bytes, or an empty view when unreadable.
  ///
  /// The view is invalidated by the next call.
  std::string_view read(const std::filesystem::path &path) {
    const auto file = fcitx::StandardPaths::openPath(path);
    std::size_t size = 0;
    while (file.isValid() && size < buffer_.size()) {
      const auto count = fcitx::fs::safeRead(file.fd(), buffer_.data() + size,
                                             buffer_.size() - size);
      if (count <= 0) {
        break;
      }
      size += static_cast<std::size_t>(count);
    }
    return std::string_view(buffer_).substr(0, size);
  }

private:
  std::string buffer_;
};

/// Adds a program name unless it cannot be stored in the comma-separated
/// registry.
void addProgram(ProgramNames &programs, std::string_view rawName) {
  const auto name = fcitx::stringutils::trimView(rawName);
  const auto isSeparator = [](char character) {
    return character == ',' || fcitx::charutils::isspace(character);
  };
  if (!name.empty() && std::none_of(name.begin(), name.end(), isSeparator)) {
    programs.emplace(name);
  }
}

/// Returns every non-empty string stored under key in Valve's VDF format.
std::vector<std::string> vdfValues(std::string_view text,
                                   std::string_view key) {
  std::vector<std::string> values;
  const auto quotedKey = '"' + std::string(key) + '"';
  auto position = text.find(quotedKey);
  while (position != std::string_view::npos) {
    position += quotedKey.size();
    const auto open = text.find_first_not_of(" \t\r\n", position);
    if (open == std::string_view::npos) {
      break;
    }
    if (text[open] == '"') {
      const auto close = text.find('"', open + 1);
      if (close == std::string_view::npos) {
        break;
      }
      if (close > open + 1) {
        values.emplace_back(text.substr(open + 1, close - open - 1));
      }
      position = close + 1;
    }
    position = text.find(quotedKey, position);
  }
  return values;
}

/// Returns the default Steam directories plus all configured libraries.
std::set<std::filesystem::path> steamLibraries() {
  std::set<std::filesystem::path> roots{
      fcitx::StandardPaths::global().userDirectory(
          fcitx::StandardPathsType::Data) /
      "Steam"};
  if (const auto home = fcitx::getEnvironment("HOME")) {
    const std::filesystem::path base(*home);
    roots.insert(base / ".local/share/Steam");
    roots.insert(base / ".steam/steam");
    roots.insert(base / ".var/app/com.valvesoftware.Steam/.local/share/Steam");
  }

  BoundedReader reader(kMaximumLibraryIndex);
  auto libraries = roots;
  for (const auto &root : roots) {
    for (auto &path : vdfValues(
             reader.read(root / "steamapps/libraryfolders.vdf"), "path")) {
      libraries.emplace(std::move(path));
    }
  }
  return libraries;
}

} // namespace

std::optional<std::string>
steamIdFromEnvironment(std::string_view environment) {
  std::string_view app;
  std::string_view game;
  for (auto end = environment.find('\0'); end != std::string_view::npos;
       end = environment.find('\0')) {
    auto entry = environment.substr(0, end);
    environment.remove_prefix(end + 1);
    if (fcitx::stringutils::consumePrefix(entry, "SteamAppId=")) {
      app = entry;
    } else if (fcitx::stringutils::consumePrefix(entry, "SteamGameId=")) {
      game = entry;
    }
  }
  // Prefer AppID: GameID may encode additional launch information.
  for (const auto id : {app, game}) {
    if (isValidId(id)) {
      return std::string(id);
    }
  }
  return std::nullopt;
}

RunningSteamGames runningSteamGames(const std::filesystem::path &proc) {
  RunningSteamGames result;
  BoundedReader reader(kMaximumEnvironment);
  std::error_code error;
  std::filesystem::directory_iterator it(proc, error);
  for (; !error && it != std::filesystem::directory_iterator();
       it.increment(error)) {
    const auto &process = it->path();
    if (!isValidId(process.filename().native())) {
      continue;
    }
    struct stat status{};
    if (::stat(process.c_str(), &status) != 0 || status.st_uid != ::getuid()) {
      continue;
    }
    const auto id = steamIdFromEnvironment(reader.read(process / "environ"));
    if (!id) {
      continue;
    }

    auto &programs = result[*id];
    addProgram(programs, reader.read(process / "comm"));
    const auto command = reader.read(process / "cmdline");
    addProgram(programs,
               fcitx::fs::baseName(command.substr(0, command.find('\0'))));
    if (const auto executable = fcitx::fs::readlink(process / "exe")) {
      addProgram(programs, fcitx::fs::baseName(*executable));
    }
  }
  return result;
}

std::string steamGameName(const std::string &id) {
  BoundedReader reader(kMaximumManifest);
  const auto manifest =
      std::filesystem::path("steamapps") / ("appmanifest_" + id + ".acf");
  for (const auto &library : steamLibraries()) {
    if (auto names = vdfValues(reader.read(library / manifest), "name");
        !names.empty()) {
      return std::move(names.front());
    }
  }
  return {};
}

bool shouldExcludeGameInput(std::string_view program,
                            const ProgramNames &gamePrograms, bool enabled,
                            bool running, bool unknownFallback) {
  if (!enabled || !running) {
    return false;
  }
  return program.empty() ? unknownFallback : gamePrograms.contains(program);
}

} // namespace inputcounter
