// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_DBMANAGER_H
#define FCITX5_INPUT_COUNTER_IC_DBMANAGER_H

#include <cstdint>
#include <map>
#include <string>

#include "addon/core/database/ic_db.h"
#include "common/game_types.h"
#include "common/statistics_types.h"

namespace inputcounter {

class DatabaseManager final {
public:
  DatabaseManager();

  explicit DatabaseManager(const std::string &path);
  DatabaseManager &operator=(DatabaseManager &&) = delete;

  StatisticsSummary summary(std::int64_t todayStart,
                            std::int64_t last24HoursStart,
                            std::int64_t last7DaysStart);
  InputCounts countsBetween(std::int64_t start, std::int64_t end);

  const GameRecords &games() const { return games_; }

  void setGame(const std::string &id, GameRecord game);
  void removeGame(const std::string &id);
  void recordChars(std::int64_t unixSeconds, std::uint64_t chars);
  void recordKeyPress(std::int64_t unixSeconds);
  void reset();
  void flush();

private:
  Database db_;
  Statement bucket_;
  std::map<std::int64_t, InputCounts> pending_;
  GameRecords games_;
};

}

#endif
