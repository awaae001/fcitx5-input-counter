// SPDX-License-Identifier: MIT

//! Exercises custom chart range validation and bucketing.

#include "viewer/chart_range.h"

#include <cstddef>
#include <variant>

#include "test_support.h"

namespace {

using inputcounter::ChartRange;
using inputcounter::ChartRangeError;
using inputcounter::ChartScale;
using inputcounter::test::require;

QDateTime at(int year, int month, int day, int hour = 0, int minute = 0) {
  return QDateTime(QDate(year, month, day), QTime(hour, minute));
}

bool failsWith(const std::variant<ChartRange, ChartRangeError> &result,
               ChartRangeError expected) {
  const auto *error = std::get_if<ChartRangeError>(&result);
  return error != nullptr && *error == expected;
}

void rejects_unusable_ranges() {
  const auto start = at(2025, 1, 1);
  require(failsWith(ChartRange::create({}, start, ChartScale::OneDay),
                    ChartRangeError::InvalidTime),
          "invalid start was accepted");
  require(failsWith(ChartRange::create(start, start, ChartScale::OneDay),
                    ChartRangeError::EndNotAfterStart),
          "empty range was accepted");
  require(ChartRange::countBuckets(start, start, ChartScale::OneDay) == 0,
          "empty range had buckets");
}

void covers_range_with_contiguous_buckets() {
  const auto start = at(2025, 1, 15, 9, 20);
  const auto end = at(2025, 2, 3, 17, 40);
  for (const auto scale :
       {ChartScale::OneHour, ChartScale::SixHours, ChartScale::TwelveHours,
        ChartScale::OneDay, ChartScale::OneWeek, ChartScale::OneMonth}) {
    const auto range =
        std::get<ChartRange>(ChartRange::create(start, end, scale));
    const auto &buckets = range.buckets();
    require(range.start() == at(2025, 1, 15, 9), "start was not rounded down");
    require(range.end() == at(2025, 2, 3, 18), "end was not rounded up");
    require(buckets.size() == ChartRange::countBuckets(start, end, scale),
            "bucket count did not match the created buckets");
    for (std::size_t index = 0; index < buckets.size(); ++index) {
      require(buckets[index].start < buckets[index].end, "bucket was empty");
      require(index == 0 || buckets[index - 1].end == buckets[index].start,
              "buckets were not contiguous");
    }
  }
}

void keeps_month_end_after_short_months() {
  const auto range = std::get<ChartRange>(ChartRange::create(
      at(2025, 1, 31), at(2025, 5, 31), ChartScale::OneMonth));
  require(range.buckets().size() == 4, "month count was incorrect");
  require(range.buckets()[1].start == at(2025, 2, 28),
          "short month boundary was incorrect");
  require(range.buckets()[2].start == at(2025, 3, 31),
          "short month shifted the following boundary");
}

void limits_bucket_count() {
  const auto start = at(2025, 1, 1);
  constexpr auto limit = static_cast<int>(ChartRange::kMaximumBuckets);
  require(std::holds_alternative<ChartRange>(ChartRange::create(
              start, start.addDays(limit), ChartScale::OneDay)),
          "range at the limit was rejected");
  require(failsWith(ChartRange::create(start, start.addDays(limit + 1),
                                       ChartScale::OneDay),
                    ChartRangeError::TooManyBuckets),
          "range over the limit was accepted");
}

/// Counting used to step through every bucket, freezing the range dialog.
void counts_huge_ranges() {
  const auto start = at(2025, 1, 1);
  const auto end = at(9999, 1, 1);
  const auto days = static_cast<std::size_t>(start.daysTo(end));
  require(ChartRange::countBuckets(start, end, ChartScale::OneDay) == days,
          "huge daily range was miscounted");
  require(ChartRange::countBuckets(start, end, ChartScale::OneMonth) ==
              (9999 - 2025) * 12,
          "huge monthly range was miscounted");
}

} // namespace

int main() {
  rejects_unusable_ranges();
  covers_range_with_contiguous_buckets();
  keeps_month_end_after_short_months();
  limits_bucket_count();
  counts_huge_ranges();
}
