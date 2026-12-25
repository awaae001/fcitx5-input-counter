// SPDX-License-Identifier: MIT

//! Implements the persisted registry of detected Steam apps.

#include "addon/steam_game_registry.h"

#include <fcitx-config/iniparser.h>
#include <fcitx-utils/stringutils.h>

namespace inputcounter {

namespace {

constexpr char kRegistryPath[] = "conf/inputcounter-steam-games.conf";
constexpr char kName[] = "Name";
constexpr char kPrograms[] = "Programs";
constexpr char kConfirmed[] = "Confirmed";
constexpr char kIgnored[] = "Ignored";

std::string valuePath(const std::string &id, const char *key) {
  return id + "/" + key;
}

} // namespace

void SteamGameRegistry::reload() {
  games_ = fcitx::RawConfig();
  fcitx::readAsIni(games_, kRegistryPath);
}

void SteamGameRegistry::save() const {
  fcitx::safeSaveAsIni(games_, kRegistryPath);
}

bool SteamGameRegistry::update(const std::string &id, const std::string &name,
                               const ProgramNames &programs) {
  bool changed = false;
  if (!games_.get(id)) {
    setDecision(id, SteamGameDecision::Undecided);
    changed = true;
  }
  if (!name.empty()) {
    changed |= setValue(id, kName, name);
  }
  changed |= setValue(id, kPrograms, fcitx::stringutils::join(programs, ","));
  return changed;
}

std::string SteamGameRegistry::name(const std::string &id) const {
  const auto *value = games_.valueByPath(valuePath(id, kName));
  return value != nullptr ? *value : std::string();
}

SteamGameDecision SteamGameRegistry::decision(const std::string &id) const {
  if (flag(id, kIgnored)) {
    return SteamGameDecision::Ignored;
  }
  return flag(id, kConfirmed) ? SteamGameDecision::Confirmed
                              : SteamGameDecision::Undecided;
}

void SteamGameRegistry::setDecision(const std::string &id,
                                    SteamGameDecision decision) {
  const auto store = [&](const char *key, SteamGameDecision expected) {
    setValue(id, key, decision == expected ? "True" : "False");
  };
  store(kConfirmed, SteamGameDecision::Confirmed);
  store(kIgnored, SteamGameDecision::Ignored);
}

bool SteamGameRegistry::setValue(const std::string &id, const char *key,
                                 const std::string &value) {
  const auto path = valuePath(id, key);
  if (const auto *current = games_.valueByPath(path);
      current != nullptr && *current == value) {
    return false;
  }
  games_.setValueByPath(path, value);
  return true;
}

bool SteamGameRegistry::flag(const std::string &id, const char *key) const {
  const auto *value = games_.valueByPath(valuePath(id, key));
  return value != nullptr && *value == "True";
}

} // namespace inputcounter
