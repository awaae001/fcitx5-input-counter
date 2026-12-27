// SPDX-License-Identifier: MIT

#include "viewer/data/chart_query.h"

#include <cstddef>
#include <cstdint>
#include <utility>

#include "test_support.h"
#include "viewer/data/chart_range.h"

namespace {

using inputcounter::ChartPage;
using inputcounter::ChartQuery;
using inputcounter::chartQuery;
using inputcounter::ChartRange;
using inputcounter::ChartScale;
using inputcounter::StatisticsSummary;
using inputcounter::summaryQuery;
using inputcounter::test::require;

constexpr StatisticsSummary kSinceEpoch{1, 0, 0, 0, true, 0};

void require_contiguous(const ChartQuery &query, std::size_t size) {
  require(std::size_t(query.bars.size()) == size,
          "chart had the wrong bar count");
  require(std::size_t(query.ranges.size()) == size,
          "bars and ranges did not match");
  for (std::size_t index = 1; index < size; ++index) {
    require(query.ranges[index - 1].end == query.ranges[index].start,
            "chart ranges were not contiguous");
  }
}

void builds_twenty_four_hours() {
  constexpr std::int64_t now = 100 * 3600 + 123;
  const auto query = chartQuery(ChartPage::Last24Hours, {}, nullptr, now);

  require_contiguous(query, 24);
  require(summaryQuery(now).last24HoursStart == query.ranges.front().start,
          "summary and chart used different 24-hour windows");
  for (const auto &[start, end] : query.ranges) {
    require(end - start == 3600, "hour range had the wrong duration");
  }
}

void builds_one_bar_per_calendar_year() {
  constexpr std::int64_t now = 2 * 365 * 24 * 3600;
  const auto query = chartQuery(ChartPage::AllTime, kSinceEpoch, nullptr, now);

  require_contiguous(query, 3);
  require(query.bars.front().label == QStringLiteral("1970"),
          "first year label was incorrect");
  require(query.bars.back().label == QStringLiteral("1972"),
          "last year label was incorrect");
}

void ends_calendar_charts_at_the_current_time() {
  constexpr std::int64_t now = 1'700'000'000;
  constexpr std::pair<ChartPage, std::size_t> cases[] = {
      {ChartPage::Last7Days, 28},
      {ChartPage::Last30Days, 30},
      {ChartPage::Last12Months, 12},
  };
  for (const auto &[page, size] : cases) {
    const auto query = chartQuery(page, {}, nullptr, now);
    require_contiguous(query, size);
    require(query.ranges.back().start <= now && now < query.ranges.back().end,
            "last range did not contain the current time");
  }
}

void builds_custom_range() {
  const QDateTime start(QDate(2024, 1, 1), QTime(0, 0));
  const auto range =
      ChartRange::create(start, start.addDays(3), ChartScale::OneDay);
  const auto query =
      chartQuery(ChartPage::Custom, {}, &std::get<ChartRange>(range), 0);

  require_contiguous(query, 3);
  require(query.ranges.front().start == start.toSecsSinceEpoch(),
          "custom range started at the wrong time");
  require(query.bars.back().label == QStringLiteral("2024-01-03"),
          "custom range label was incorrect");
}

void has_nothing_to_query_without_data() {
  require(chartQuery(ChartPage::AllTime, {}, nullptr, 0).ranges.empty(),
          "empty statistics produced a chart");
  require(chartQuery(ChartPage::Custom, {}, nullptr, 0).ranges.empty(),
          "missing custom range produced a chart");
}

}

int main() {
  builds_twenty_four_hours();
  builds_one_bar_per_calendar_year();
  ends_calendar_charts_at_the_current_time();
  builds_custom_range();
  has_nothing_to_query_without_data();
}
