// SPDX-License-Identifier: MIT

#include "addon/core/ic_dbmanager.h"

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

void sums_hours_inside_a_range() {
  DatabaseManager database(":memory:");
  database.recordChars(0, 2);
  database.recordChars(3600, 3);
  database.flush();
  database.recordChars(3600, 1);
  database.recordChars(7200, 5);

  require(database.countsBetween(0, 7200).chars == 6,
          "range total was incorrect");
  require(database.countsBetween(7200, 10800).chars == 5,
          "range start was not included");
  require(database.countsBetween(10800, 14400).chars == 0,
          "empty range had a nonzero total");
  require(database.summary(0, 0, 0).total == 11,
          "reading counts twice changed the total");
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
  sums_hours_inside_a_range();
  sums_independent_summary_windows();
  reports_empty_summary();
  discards_pending_counts_on_reset();
}
