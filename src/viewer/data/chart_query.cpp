// SPDX-License-Identifier: MIT

#include "viewer/data/chart_query.h"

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

ChartQuery hoursQuery(std::int64_t now, int count, int hoursPerBar,
                      const QString &labelFormat) {
  const auto length = hoursPerBar * kHour;
  auto start = hourStartOf(now) + kHour - count * length;
  ChartQuery query;
  for (int index = 0; index < count; ++index, start += length) {
    query.ranges.push_back({start, start + length});
    query.bars.push_back(
        {QDateTime::fromSecsSinceEpoch(start).toString(labelFormat)});
  }
  return query;
}

template <typename DateAt>
ChartQuery calendarQuery(int count, const QString &labelFormat, DateAt dateAt) {
  ChartQuery query;
  for (int index = 0; index < count; ++index) {
    const QDate date = dateAt(index);
    query.ranges.push_back({startOfDay(date), startOfDay(dateAt(index + 1))});
    query.bars.push_back({date.toString(labelFormat)});
  }
  return query;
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

  ChartQuery query;
  for (const auto &[start, end] : range.buckets()) {
    query.ranges.push_back({start.toSecsSinceEpoch(), end.toSecsSinceEpoch()});
    query.bars.push_back({start.toString(labelFormat)});
  }
  return query;
}

}

SummaryQuery summaryQuery(std::int64_t now) {
  const auto today = localDate(now);
  return {startOfDay(today), hourStartOf(now) - 23 * kHour,
          startOfDay(today.addDays(-6))};
}

ChartQuery chartQuery(ChartPage page, const StatisticsSummary &summary,
                      const ChartRange *customRange, std::int64_t now) {
  const auto today = localDate(now);
  switch (page) {
  case ChartPage::Last24Hours:
    return hoursQuery(now, 24, 1, QStringLiteral("HH"));
  case ChartPage::Last7Days:
    return hoursQuery(now, 7 * 4, 6, QStringLiteral("MM-dd HH:mm"));
  case ChartPage::Last30Days:
    return calendarQuery(30, QStringLiteral("MM-dd"), [today](int index) {
      return today.addDays(index - 29);
    });
  case ChartPage::Last12Months:
    return calendarQuery(
        12, QStringLiteral("yyyy-MM"),
        [first = QDate(today.year(), today.month(), 1)](int index) {
          return first.addMonths(index - 11);
        });
  case ChartPage::AllTime: {
    if (!summary.hasData) {
      return {};
    }
    const auto firstYear = localDate(summary.firstHour).year();
    return calendarQuery(
        today.year() - firstYear + 1, QStringLiteral("yyyy"),
        [firstYear](int index) { return QDate(firstYear + index, 1, 1); });
  }
  case ChartPage::Custom:
    return customRange ? customQuery(*customRange) : ChartQuery{};
  }
  return {};
}

}
