// SPDX-License-Identifier: MIT

#include "addon/core/ic_steam.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <system_error>
#include <utility>

#include <fcitx-utils/charutils.h>
#include <fcitx-utils/fs.h>
#include <fcitx-utils/standardpaths.h>
#include <fcitx-utils/stringutils.h>

namespace inputcounter {

namespace {

bool isValidId(std::string_view id) {
  return !id.empty() && id.size() <= 20 && id.front() != '0' &&
         std::all_of(id.begin(), id.end(), fcitx::charutils::isdigit);
}

std::optional<SteamGames::value_type>
steamGameFromEnvironment(std::string_view environment) {
  std::string_view app;
  std::string_view game;
  std::string_view directory;
  for (auto end = environment.find('\0'); end != std::string_view::npos;
       end = environment.find('\0')) {
    auto entry = environment.substr(0, end);
    environment.remove_prefix(end + 1);
    if (fcitx::stringutils::consumePrefix(entry, "SteamAppId=")) {
      app = entry;
    } else if (fcitx::stringutils::consumePrefix(entry, "SteamGameId=")) {
      game = entry;
    } else if (fcitx::stringutils::consumePrefix(
                   entry, "STEAM_COMPAT_INSTALL_PATH=")) {
      directory = entry;
    }
  }
  for (const auto id : {app, game}) {
    if (isValidId(id)) {
      return SteamGames::value_type(id, fcitx::fs::baseName(directory));
    }
  }
  return std::nullopt;
}

class ProcessReader final {
public:
  std::string_view read(const std::filesystem::path &path) {
    const auto file = fcitx::StandardPaths::openPath(path);
    std::size_t size = 0;
    while (file.isValid() && size < kCapacity) {
      // SAFETY: size < kCapacity, and the read is limited to what remains.
      const auto count = fcitx::fs::safeRead(file.fd(), buffer_.get() + size,
                                             kCapacity - size);
      if (count <= 0) {
        break;
      }
      size += static_cast<std::size_t>(count);
    }
    return {buffer_.get(), size};
  }

private:
  static constexpr std::size_t kCapacity = 64 * 1024;
  std::unique_ptr<char[]> buffer_ =
      std::make_unique_for_overwrite<char[]>(kCapacity);
};

bool runsProgram(const std::filesystem::path &process, std::string_view program,
                 ProcessReader &reader) {
  if (const auto executable = fcitx::fs::readlink(process / "exe");
      executable && fcitx::fs::baseName(*executable) == program) {
    return true;
  }
  if (fcitx::stringutils::trimView(reader.read(process / "comm")) == program) {
    return true;
  }
  // Wine keeps the Windows path here but names its Wayland windows after the
  // lowercased file name.
  auto command = reader.read(process / "cmdline");
  command = command.substr(0, command.find('\0'));
  command.remove_prefix(command.find_last_of("/\\") + 1);
  return std::ranges::equal(command, program, {}, fcitx::charutils::tolower,
                            fcitx::charutils::tolower);
}

}

SteamGames steamGamesForProgram(std::string_view program,
                                const std::filesystem::path &proc) {
  SteamGames result;
  if (program.empty()) {
    return result;
  }
  ProcessReader reader;
  std::error_code error;
  std::filesystem::directory_iterator it(proc, error);
  for (; !error && it != std::filesystem::directory_iterator();
       it.increment(error)) {
    const auto &process = it->path();
    if (!isValidId(process.filename().native())) {
      continue;
    }
    // Few processes come from Steam, so this spares matching all the others.
    auto game = steamGameFromEnvironment(reader.read(process / "environ"));
    if (game && runsProgram(process, program, reader)) {
      result.insert(std::move(*game));
    }
  }
  return result;
}

}
