// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_RANGE_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_CHART_RANGE_H

#include <cstddef>
#include <variant>
#include <vector>

#include <QDateTime>

#include "common/statistics_types.h"

namespace inputcounter {

enum class ChartScale {
  OneHour,
  SixHours,
  TwelveHours,
  OneDay,
  OneWeek,
  OneMonth,
};

struct TimeBucket final {
  QDateTime start;
  QDateTime end;
};

enum class ChartRangeError {
  InvalidTime,
  EndNotAfterStart,
  TooManyBuckets,
};

QDateTime ceilToHour(QDateTime value);

class ChartRange final {
public:
  static constexpr std::size_t kMaximumBuckets = kMaximumStatisticsBuckets;

  static std::variant<ChartRange, ChartRangeError>
  create(QDateTime start, QDateTime end, ChartScale scale);

  static std::size_t countBuckets(QDateTime start, QDateTime end,
                                  ChartScale scale);

  const QDateTime &start() const { return buckets_.front().start; }
  const QDateTime &end() const { return buckets_.back().end; }
  ChartScale scale() const { return scale_; }

  const std::vector<TimeBucket> &buckets() const { return buckets_; }

private:
  ChartRange(ChartScale scale, std::vector<TimeBucket> buckets);

  ChartScale scale_;
  std::vector<TimeBucket> buckets_;
};

}

#endif
