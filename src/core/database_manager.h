// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_DATABASE_MANAGER_H
#define FCITX5_INPUT_COUNTER_DATABASE_MANAGER_H

#include <cstdint>
#include <map>
#include <string>

#include <sqlite3.h>

#include <fcitx-utils/misc.h>

#include "common/game_types.h"
#include "common/statistics_types.h"

namespace inputcounter {

class DatabaseManager final {
public:
  DatabaseManager();

  explicit DatabaseManager(const std::string &path);

  void recordChars(std::int64_t unixSeconds, std::uint64_t chars);

  void flush();

  StatisticsSummary summary(std::int64_t todayStart,
                            std::int64_t last24HoursStart,
                            std::int64_t last7DaysStart);

  // Counts the hours in [start, end).
  std::uint64_t charsBetween(std::int64_t start, std::int64_t end);

  void reset();

  const GameRecords &games() const { return games_; }

  void setGame(const std::string &id, const GameRecord &game);
  void removeGame(const std::string &id);

private:
  fcitx::UniqueCPtr<sqlite3, sqlite3_close> db_;
  std::map<std::int64_t, std::uint64_t> pending_;
  GameRecords games_;
};

}

#endif
