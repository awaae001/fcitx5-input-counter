// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_STEAM_H
#define FCITX5_INPUT_COUNTER_IC_STEAM_H

#include <filesystem>
#include <set>
#include <string>
#include <string_view>

namespace inputcounter {

std::set<std::string>
steamIdsForProgram(std::string_view program,
                   const std::filesystem::path &proc = "/proc");

std::string steamGameName(const std::string &id);

}

#endif
