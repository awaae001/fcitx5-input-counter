// SPDX-License-Identifier: MIT

//! Implements custom chart range validation and calendar-aware bucketing.

#include "viewer/chart_range.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <utility>

#include <QTime>

namespace inputcounter {

namespace {

QDateTime floorToHour(QDateTime value) {
  value.setTime(QTime(value.time().hour(), 0));
  return value;
}

/// Length of one bucket in exactly one of the supported units.
struct Step final {
  int hours = 0;
  int days = 0;
  int months = 0;
};

constexpr Step stepOf(ChartScale scale) {
  switch (scale) {
  case ChartScale::OneHour:
    return {.hours = 1};
  case ChartScale::SixHours:
    return {.hours = 6};
  case ChartScale::TwelveHours:
    return {.hours = 12};
  case ChartScale::OneDay:
    return {.days = 1};
  case ChartScale::OneWeek:
    return {.days = 7};
  case ChartScale::OneMonth:
    return {.months = 1};
  }
  return {};
}

/// Returns the boundary index steps after start.
///
/// Boundaries are derived from start rather than from each other, so a short
/// month or a DST change cannot shift the ones that follow it.
QDateTime boundary(const QDateTime &start, Step step, std::int64_t index) {
  if (step.hours != 0) {
    return start.addSecs(index * step.hours * 60 * 60);
  }
  if (step.days != 0) {
    return start.addDays(index * step.days);
  }
  return start.addMonths(static_cast<int>(index * step.months));
}

/// Expands both ends to whole hours, or explains why the range is unusable.
std::optional<ChartRangeError> normalize(QDateTime &start, QDateTime &end) {
  if (!start.isValid() || !end.isValid()) {
    return ChartRangeError::InvalidTime;
  }
  start = floorToHour(std::move(start));
  end = ceilToHour(std::move(end));
  if (end <= start) {
    return ChartRangeError::EndNotAfterStart;
  }
  return std::nullopt;
}

} // namespace

QDateTime ceilToHour(QDateTime value) {
  auto floored = floorToHour(value);
  return floored < value ? floored.addSecs(60 * 60) : floored;
}

ChartRange::ChartRange(ChartScale scale, std::vector<TimeBucket> buckets)
    : scale_(scale), buckets_(std::move(buckets)) {}

std::size_t ChartRange::countBuckets(QDateTime start, QDateTime end,
                                     ChartScale scale) {
  if (normalize(start, end)) {
    return 0;
  }

  // Start from a lower bound that is at most a step short of the end.
  const auto step = stepOf(scale);
  std::int64_t count = 0;
  if (step.hours != 0) {
    count = start.secsTo(end) / (step.hours * 60 * 60);
  } else if (step.days != 0) {
    count = start.daysTo(end) / step.days;
  } else {
    const auto first = start.date();
    const auto last = end.date();
    count = ((last.year() - first.year()) * 12 + last.month() - first.month()) /
            step.months;
  }
  if (boundary(start, step, count) < end) {
    ++count;
  }
  return static_cast<std::size_t>(count);
}

std::variant<ChartRange, ChartRangeError>
ChartRange::create(QDateTime start, QDateTime end, ChartScale scale) {
  if (const auto error = normalize(start, end)) {
    return *error;
  }
  const auto count = countBuckets(start, end, scale);
  if (count > kMaximumBuckets) {
    return ChartRangeError::TooManyBuckets;
  }

  const auto step = stepOf(scale);
  std::vector<TimeBucket> buckets;
  buckets.reserve(count);
  auto cursor = start;
  for (std::size_t index = 1; index <= count; ++index) {
    auto next =
        std::min(boundary(start, step, static_cast<std::int64_t>(index)), end);
    if (!next.isValid() || next <= cursor) {
      return ChartRangeError::InvalidTime;
    }
    buckets.push_back({cursor, next});
    cursor = std::move(next);
  }
  return ChartRange(scale, std::move(buckets));
}

} // namespace inputcounter
