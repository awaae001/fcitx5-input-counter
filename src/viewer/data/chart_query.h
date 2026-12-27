// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_QUERY_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_QUERY_H

#include <cstdint>
#include <vector>

#include <QList>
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

struct ChartBar final {
  QString label;
  std::uint64_t count = 0;
};

using ChartBars = std::vector<ChartBar>;

// bars[i] shows the count of ranges[i].
struct ChartQuery final {
  QList<TimeRange> ranges;
  ChartBars bars;
};

struct Snapshot final {
  StatisticsSummary summary;
  ChartBars bars;
};

SummaryQuery summaryQuery(std::int64_t now);
ChartQuery chartQuery(ChartPage page, const StatisticsSummary &summary,
                      const ChartRange *customRange, std::int64_t now);

}

#endif
