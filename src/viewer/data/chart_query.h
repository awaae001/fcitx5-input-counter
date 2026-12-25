// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_QUERY_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_QUERY_H

#include <cstdint>
#include <optional>
#include <vector>

#include <QString>

#include "common/statistics_types.h"

namespace inputcounter {

class ChartRange;

enum class ChartPage {
  Last24Hours,
  Last7Days,
  Last30Days,
  Last12Months,
  AllTime,
  Custom,
};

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

struct ChartBar final {
  QString label;
  std::uint64_t count;
};

using ChartBars = std::vector<ChartBar>;

struct Snapshot final {
  StatisticsSummary summary;
  ChartBars bars;
};

SummaryQuery summaryQuery(std::int64_t now);
ChartQuery last24HoursQuery(std::int64_t now);
ChartQuery last7DaysQuery(std::int64_t now);
ChartQuery last30DaysQuery(std::int64_t now);
ChartQuery last12MonthsQuery(std::int64_t now);
ChartQuery allTimeQuery(std::int64_t firstHour, std::int64_t now);
ChartQuery customQuery(const ChartRange &range);

ChartQuery chartQuery(ChartPage page, const StatisticsSummary &summary,
                      const ChartRange *customRange, std::int64_t now);

std::vector<TimeRange> ranges(const ChartQuery &query);

std::optional<ChartBars> makeBars(const ChartQuery &query,
                                  const std::vector<std::uint64_t> &counts);

}

#endif
