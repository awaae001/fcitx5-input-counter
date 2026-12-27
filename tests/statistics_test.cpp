// SPDX-License-Identifier: MIT

#include "core/database_manager.h"

#include <stdexcept>
#include <vector>

#include "test_support.h"

namespace {

using inputcounter::DatabaseManager;
using inputcounter::test::require;

void includes_pending_counts_in_summary() {
  DatabaseManager database(":memory:");
  database.recordChars(7200, 7);

  const auto summary = database.summary(0, 3600, 7200);
  require(summary.total == 7, "pending total was omitted");
  require(summary.today == 7, "pending daily count was omitted");
  require(summary.last24Hours == 7, "pending rolling count was omitted");
  require(summary.last7Days == 7, "pending weekly count was omitted");
  require(summary.hasData && summary.firstHour == 7200,
          "first persisted hour was incorrect");
}

void sums_ordered_buckets() {
  DatabaseManager database(":memory:");
  database.recordChars(0, 2);
  database.recordChars(3600, 3);
  database.flush();
  database.recordChars(3600, 1);
  database.recordChars(7200, 5);
  database.recordChars(10800, 9);

  const auto counts = database.bucketCounts({{0, 7200}, {7200, 10800}});
  require(counts == std::vector<std::uint64_t>{6, 5},
          "bucket totals were incorrect");
  require(database.summary(0, 0, 0).total == 20,
          "reading counts twice changed the total");
}

void skips_gaps_and_keeps_empty_buckets() {
  DatabaseManager database(":memory:");
  database.recordChars(3600, 7);
  database.recordChars(7200, 3);

  const auto counts =
      database.bucketCounts({{0, 3600}, {7200, 10800}, {10800, 14400}});
  require(counts == std::vector<std::uint64_t>{0, 3, 0},
          "gap or empty bucket shifted the counts");
  require(database.bucketCounts({}).empty(), "empty query returned counts");
}

void limits_bucket_count() {
  DatabaseManager database(":memory:");
  std::vector<inputcounter::TimeRange> ranges(
      inputcounter::kMaximumStatisticsBuckets + 1);
  try {
    database.bucketCounts(ranges);
  } catch (const std::invalid_argument &) {
    return;
  }
  require(false, "oversized query was accepted");
}

void sums_independent_summary_windows() {
  DatabaseManager database(":memory:");
  database.recordChars(0, 2);
  database.recordChars(3600, 3);
  database.recordChars(7200, 5);

  const auto summary = database.summary(7200, 3600, 0);
  require(summary.total == 10, "total summary count was incorrect");
  require(summary.today == 5, "daily summary window was incorrect");
  require(summary.last24Hours == 8, "rolling summary window was incorrect");
  require(summary.last7Days == 10, "weekly summary window was incorrect");
}

void reports_empty_summary() {
  DatabaseManager database(":memory:");
  const auto summary = database.summary(0, 0, 0);
  require(summary.total == 0, "empty summary had a nonzero total");
  require(!summary.hasData, "empty summary reported stored data");
}

void discards_pending_counts_on_reset() {
  DatabaseManager database(":memory:");
  database.recordChars(0, 2);
  database.flush();
  database.recordChars(3600, 3);

  database.reset();
  require(database.summary(0, 0, 0).total == 0,
          "pending counts were restored after reset");
}

}

int main() {
  includes_pending_counts_in_summary();
  sums_ordered_buckets();
  skips_gaps_and_keeps_empty_buckets();
  limits_bucket_count();
  sums_independent_summary_windows();
  reports_empty_summary();
  discards_pending_counts_on_reset();
}
