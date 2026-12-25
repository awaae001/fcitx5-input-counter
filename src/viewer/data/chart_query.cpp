// SPDX-License-Identifier: MIT

#include "viewer/data/chart_query.h"

#include <algorithm>

#include <QDate>
#include <QDateTime>
#include <QTime>

#include "viewer/data/chart_range.h"

namespace inputcounter {

namespace {

constexpr std::int64_t kHour = 3600;

QDate localDate(std::int64_t unixSeconds) {
  return QDateTime::fromSecsSinceEpoch(unixSeconds).date();
}

std::int64_t startOfDay(QDate date) {
  return QDateTime(date, QTime(0, 0)).toSecsSinceEpoch();
}

ChartQuery recentHoursQuery(std::int64_t now, int count, int hoursPerBar,
                            const QString &labelFormat) {
  const auto end = hourStartOf(now) + kHour;
  const auto length = hoursPerBar * kHour;
  ChartQuery result;
  result.reserve(count);
  for (int remaining = count; remaining > 0; --remaining) {
    const auto start = end - remaining * length;
    result.push_back({
        {start, start + length},
        QDateTime::fromSecsSinceEpoch(start).toString(labelFormat),
    });
  }
  return result;
}

template <typename DateAt>
ChartQuery calendarQuery(int count, const QString &labelFormat, DateAt dateAt) {
  ChartQuery result;
  result.reserve(std::max(count, 0));
  for (int index = 0; index < count; ++index) {
    const QDate date = dateAt(index);
    result.push_back({
        {startOfDay(date), startOfDay(dateAt(index + 1))},
        date.toString(labelFormat),
    });
  }
  return result;
}

}

SummaryQuery summaryQuery(std::int64_t now) {
  const auto today = localDate(now);
  return {startOfDay(today), hourStartOf(now) - 23 * kHour,
          startOfDay(today.addDays(-6))};
}

ChartQuery last24HoursQuery(std::int64_t now) {
  return recentHoursQuery(now, 24, 1, QStringLiteral("HH"));
}

ChartQuery last7DaysQuery(std::int64_t now) {
  return recentHoursQuery(now, 7 * 4, 6, QStringLiteral("MM-dd HH:mm"));
}

ChartQuery last30DaysQuery(std::int64_t now) {
  const auto first = localDate(now).addDays(-29);
  return calendarQuery(30, QStringLiteral("MM-dd"),
                       [first](int index) { return first.addDays(index); });
}

ChartQuery last12MonthsQuery(std::int64_t now) {
  const auto today = localDate(now);
  const auto first = QDate(today.year(), today.month(), 1).addMonths(-11);
  return calendarQuery(12, QStringLiteral("yyyy-MM"),
                       [first](int index) { return first.addMonths(index); });
}

ChartQuery allTimeQuery(std::int64_t firstHour, std::int64_t now) {
  const auto firstYear = localDate(firstHour).year();
  return calendarQuery(
      localDate(now).year() - firstYear + 1, QStringLiteral("yyyy"),
      [firstYear](int index) { return QDate(firstYear + index, 1, 1); });
}

ChartQuery customQuery(const ChartRange &range) {
  QString labelFormat;
  switch (range.scale()) {
  case ChartScale::OneHour:
  case ChartScale::SixHours:
  case ChartScale::TwelveHours:
    labelFormat = QStringLiteral("MM-dd HH:mm");
    break;
  case ChartScale::OneDay:
  case ChartScale::OneWeek:
    labelFormat = QStringLiteral("yyyy-MM-dd");
    break;
  case ChartScale::OneMonth:
    labelFormat = QStringLiteral("yyyy-MM");
    break;
  }

  ChartQuery result;
  result.reserve(range.buckets().size());
  for (const auto &bucket : range.buckets()) {
    result.push_back({
        {bucket.start.toSecsSinceEpoch(), bucket.end.toSecsSinceEpoch()},
        bucket.start.toString(labelFormat),
    });
  }
  return result;
}

ChartQuery chartQuery(ChartPage page, const StatisticsSummary &summary,
                      const ChartRange *customRange, std::int64_t now) {
  switch (page) {
  case ChartPage::Last24Hours:
    return last24HoursQuery(now);
  case ChartPage::Last7Days:
    return last7DaysQuery(now);
  case ChartPage::Last30Days:
    return last30DaysQuery(now);
  case ChartPage::Last12Months:
    return last12MonthsQuery(now);
  case ChartPage::AllTime:
    return summary.hasData ? allTimeQuery(summary.firstHour, now)
                           : ChartQuery{};
  case ChartPage::Custom:
    return customRange ? customQuery(*customRange) : ChartQuery{};
  }
  return {};
}

std::vector<TimeRange> ranges(const ChartQuery &query) {
  std::vector<TimeRange> result;
  result.reserve(query.size());
  for (const auto &bucket : query) {
    result.push_back(bucket.range);
  }
  return result;
}

std::optional<ChartBars> makeBars(const ChartQuery &query,
                                  const std::vector<std::uint64_t> &counts) {
  if (query.size() != counts.size()) {
    return std::nullopt;
  }
  ChartBars result;
  result.reserve(query.size());
  for (std::size_t index = 0; index < query.size(); ++index) {
    result.emplace_back(query[index].label, counts[index]);
  }
  return result;
}

}
