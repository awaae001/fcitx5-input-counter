// SPDX-License-Identifier: MIT

#include "addon/core/ic_steam.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <system_error>
#include <utility>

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

std::optional<std::string_view>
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
  for (const auto id : {app, game}) {
    if (isValidId(id)) {
      return id;
    }
  }
  return std::nullopt;
}

template <std::size_t Capacity> class BoundedReader final {
public:
  std::string_view read(const std::filesystem::path &path) {
    const auto file = fcitx::StandardPaths::openPath(path);
    std::size_t size = 0;
    while (file.isValid() && size < Capacity) {
      // SAFETY: size is bounded by Capacity and read writes at most the suffix.
      const auto count =
          fcitx::fs::safeRead(file.fd(), buffer_.get() + size, Capacity - size);
      if (count <= 0) {
        break;
      }
      size += static_cast<std::size_t>(count);
    }
    return {buffer_.get(), size};
  }

private:
  std::unique_ptr<char[]> buffer_ =
      std::make_unique_for_overwrite<char[]>(Capacity);
};

bool runsProgram(const std::filesystem::path &process, std::string_view program,
                 BoundedReader<kMaximumEnvironment> &reader) {
  if (const auto executable = fcitx::fs::readlink(process / "exe");
      executable && fcitx::fs::baseName(*executable) == program) {
    return true;
  }
  if (fcitx::stringutils::trimView(reader.read(process / "comm")) == program) {
    return true;
  }
  const auto command = reader.read(process / "cmdline");
  return fcitx::fs::baseName(command.substr(0, command.find('\0'))) == program;
}

std::optional<std::string_view> nextVdfValue(std::string_view &text,
                                             std::string_view quotedKey) {
  for (auto pos = text.find(quotedKey); pos != text.npos;
       pos = text.find(quotedKey)) {
    text.remove_prefix(pos + quotedKey.size());
    const auto open = text.find_first_not_of(" \t\r\n");
    if (open == text.npos || text[open] != '"') {
      continue;
    }
    text.remove_prefix(open + 1);
    const auto close = text.find('"');
    if (close == text.npos) {
      break;
    }
    const auto value = text.substr(0, close);
    text.remove_prefix(close + 1);
    if (!value.empty()) {
      return value;
    }
  }
  return std::nullopt;
}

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

  BoundedReader<kMaximumLibraryIndex> reader;
  std::set<std::filesystem::path> libraries;
  for (const auto &root : roots) {
    auto index = reader.read(root / "steamapps/libraryfolders.vdf");
    while (const auto path = nextVdfValue(index, R"("path")")) {
      libraries.emplace(*path);
    }
  }
  libraries.merge(roots);
  return libraries;
}

}

std::set<std::string> steamIdsForProgram(std::string_view program,
                                         const std::filesystem::path &proc) {
  std::set<std::string> result;
  if (program.empty()) {
    return result;
  }
  BoundedReader<kMaximumEnvironment> reader;
  std::error_code error;
  std::filesystem::directory_iterator it(proc, error);
  for (; !error && it != std::filesystem::directory_iterator();
       it.increment(error)) {
    const auto &process = it->path();
    if (!isValidId(process.filename().native())) {
      continue;
    }
    // Few processes come from Steam, so this spares matching all the others.
    const auto id = steamIdFromEnvironment(reader.read(process / "environ"));
    if (!id) {
      continue;
    }
    // The view borrows the reader's buffer, which runsProgram() overwrites.
    std::string owned(*id);
    if (runsProgram(process, program, reader)) {
      result.insert(std::move(owned));
    }
  }
  return result;
}

std::string steamGameName(const std::string &id) {
  BoundedReader<kMaximumManifest> reader;
  const auto manifest =
      std::filesystem::path("steamapps") / ("appmanifest_" + id + ".acf");
  for (const auto &library : steamLibraries()) {
    auto text = reader.read(library / manifest);
    if (const auto name = nextVdfValue(text, R"("name")")) {
      return std::string(*name);
    }
  }
  return {};
}

}
