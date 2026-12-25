// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_STATISTICS_SNAPSHOT_H
#define FCITX5_INPUT_COUNTER_VIEWER_STATISTICS_SNAPSHOT_H

#include <cstdint>
#include <utility>
#include <vector>

#include <QString>

#include "common/statistics_types.h"

namespace inputcounter {

class ChartRange;

struct SummaryQuery final {
  std::int64_t todayStart;
  std::int64_t last24HoursStart;
  std::int64_t last7DaysStart;
};

struct ChartBucket final {
  TimeRange range;
  QString label;
};

using ChartQuery = std::vector<ChartBucket>;

using ChartBars = std::vector<std::pair<QString, std::uint64_t>>;

SummaryQuery summaryQuery(std::int64_t now);
ChartQuery last24HoursQuery(std::int64_t now);
ChartQuery last7DaysQuery(std::int64_t now);
ChartQuery last30DaysQuery(std::int64_t now);
ChartQuery last12MonthsQuery(std::int64_t now);
ChartQuery allTimeQuery(std::int64_t firstHour, std::int64_t now);
ChartQuery customQuery(const ChartRange &range);

std::vector<TimeRange> ranges(const ChartQuery &query);

ChartBars makeBars(const ChartQuery &query,
                   const std::vector<std::uint64_t> &counts);

QString format(std::uint64_t value);

}

#endif
