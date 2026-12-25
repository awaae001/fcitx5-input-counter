// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STATISTICS_BACKEND_H
#define FCITX5_INPUT_COUNTER_STATISTICS_BACKEND_H

#include <cstdint>
#include <vector>

#include "common/statistics_types.h"

namespace inputcounter {

class DatabaseManager;

class StatisticsBackend final {
public:
  explicit StatisticsBackend(DatabaseManager &database) noexcept
      : database_(database) {}

  StatisticsSummary summary(std::int64_t todayStart,
                            std::int64_t last24HoursStart,
                            std::int64_t last7DaysStart);

  std::vector<std::uint64_t> bucketCounts(const std::vector<TimeRange> &ranges);

  void reset();

private:
  DatabaseManager &database_;
};

}

#endif
