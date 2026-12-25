// SPDX-License-Identifier: MIT

#include "viewer/data/chart_query.h"

#include <cstddef>
#include <cstdint>
#include <utility>

#include "test_support.h"

namespace {

using inputcounter::allTimeQuery;
using inputcounter::ChartQuery;
using inputcounter::last12MonthsQuery;
using inputcounter::last24HoursQuery;
using inputcounter::last30DaysQuery;
using inputcounter::last7DaysQuery;
using inputcounter::makeBars;
using inputcounter::ranges;
using inputcounter::summaryQuery;
using inputcounter::test::require;

void builds_twenty_four_contiguous_hour_buckets() {
  constexpr auto now = 100 * 3600 + 123;
  const auto query = last24HoursQuery(now);

  require(query.size() == 24, "hour query did not contain 24 buckets");
  require(summaryQuery(now).last24HoursStart == query.front().range.start,
          "summary and chart used different 24-hour windows");
  for (std::size_t index = 0; index < query.size(); ++index) {
    require(query[index].range.end - query[index].range.start == 3600,
            "hour bucket had the wrong duration");
    if (index > 0) {
      require(query[index - 1].range.end == query[index].range.start,
              "hour buckets were not contiguous");
    }
  }
}

void builds_one_bucket_per_calendar_year() {
  const auto query = allTimeQuery(0, 2 * 365 * 24 * 3600);

  require(query.size() == 3, "year query had the wrong bucket count");
  require(query.front().label == QStringLiteral("1970"),
          "first year label was incorrect");
  require(query.back().label == QStringLiteral("1972"),
          "last year label was incorrect");
}

void builds_contiguous_calendar_buckets() {
  constexpr std::int64_t now = 1'700'000'000;
  const std::pair<ChartQuery, std::size_t> cases[] = {
      {last7DaysQuery(now), 28},
      {last30DaysQuery(now), 30},
      {last12MonthsQuery(now), 12},
  };
  for (const auto &[query, size] : cases) {
    require(query.size() == size, "chart had the wrong bucket count");
    require(query.back().range.start <= now && now < query.back().range.end,
            "last bucket did not contain the current time");
    for (std::size_t index = 1; index < query.size(); ++index) {
      require(query[index - 1].range.end == query[index].range.start,
              "chart buckets were not contiguous");
    }
  }
}

void extracts_wire_ranges() {
  const ChartQuery query{{{0, 10}, QStringLiteral("a")},
                         {{10, 20}, QStringLiteral("b")}};

  const auto result = ranges(query);

  require(result.size() == 2 && result[0].start == 0 && result[1].end == 20,
          "wire ranges did not preserve query boundaries");
}

void pairs_counts_with_labels() {
  const ChartQuery query{{{0, 10}, QStringLiteral("a")},
                         {{10, 20}, QStringLiteral("b")}};

  const auto bars = makeBars(query, {3, 5});

  require(bars && bars->size() == 2 &&
              (*bars)[0].label == QStringLiteral("a") &&
              (*bars)[0].count == 3 && (*bars)[1].count == 5,
          "bar values did not match query labels");
  require(!makeBars(query, {3}), "missing counts were accepted");
  require(!makeBars(query, {3, 5, 7}), "extra counts were accepted");
}

}

int main() {
  builds_twenty_four_contiguous_hour_buckets();
  builds_one_bucket_per_calendar_year();
  builds_contiguous_calendar_buckets();
  extracts_wire_ranges();
  pairs_counts_with_labels();
}
