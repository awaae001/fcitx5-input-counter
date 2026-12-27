// SPDX-License-Identifier: MIT

#include "addon/core/ic_dbmanager.h"

#include "addon/core/database/ic_db.h"
#include "test_support.h"

namespace {

using inputcounter::Database;
using inputcounter::DatabaseManager;
using inputcounter::test::require;
using inputcounter::test::TemporaryDirectory;

void sums_hourly_counts_inside_a_range() {
  DatabaseManager manager(":memory:");
  manager.recordChars(3599, 2);
  manager.recordChars(3601, 3);
  manager.flush();
  manager.recordChars(3610, 4);
  manager.recordChars(7200, 5);

  require(manager.countsBetween(0, 3600).chars == 2,
          "range end was not excluded");
  require(manager.countsBetween(3600, 7200).chars == 7,
          "pending and flushed counts were not added up by hour");
  require(manager.countsBetween(0, 10800).chars == 14,
          "hours were not summed, or were flushed twice");
  require(manager.countsBetween(10800, 14400).chars == 0,
          "empty range had a nonzero total");
}

void counts_key_presses_apart_from_chars() {
  DatabaseManager manager(":memory:");
  manager.recordKeyPress(3600);
  manager.recordKeyPress(3601);
  manager.flush();
  manager.recordKeyPress(3602);
  manager.recordChars(3602, 2);

  const auto counts = manager.countsBetween(3600, 7200);
  require(counts.keys == 3, "key presses were miscounted");
  require(counts.chars == 2, "key presses were counted as chars");
}

void sums_independent_summary_windows() {
  DatabaseManager manager(":memory:");
  manager.recordChars(3661, 2);
  manager.recordChars(7200, 3);
  manager.recordChars(10800, 5);
  manager.recordChars(14400, 7);

  const auto summary = manager.summary(14400, 10800, 7200);
  require(summary.total == 17, "total summary count was incorrect");
  require(summary.today == 7, "daily summary window was incorrect");
  require(summary.last24Hours == 12, "rolling summary window was incorrect");
  require(summary.last7Days == 15, "weekly summary window was incorrect");
  require(summary.hasData && summary.firstHour == 3600,
          "first hour was incorrect or not rounded down");
}

void ignores_zero_counts() {
  DatabaseManager manager(":memory:");
  manager.recordChars(3600, 0);

  const auto summary = manager.summary(0, 0, 0);
  require(summary.total == 0, "empty summary had a nonzero total");
  require(!summary.hasData, "zero count created an hourly bucket");
}

void discards_flushed_and_pending_counts_on_reset() {
  DatabaseManager manager(":memory:");
  manager.recordChars(0, 2);
  manager.flush();
  manager.recordChars(3600, 3);

  manager.reset();
  require(!manager.summary(0, 0, 0).hasData, "counts survived a reset");
}

void upgrades_released_database() {
  TemporaryDirectory directory;
  Database(directory.databasePath())
      .exec("CREATE TABLE stats(hour INTEGER PRIMARY KEY, "
            "chars INTEGER NOT NULL CHECK(chars >= 0));"
            "PRAGMA user_version = 1;"
            "INSERT INTO stats VALUES(3600, 5);");

  DatabaseManager manager(directory.databasePath());
  manager.recordKeyPress(3600);

  const auto counts = manager.countsBetween(3600, 7200);
  require(counts.chars == 5, "upgrading lost recorded chars");
  require(counts.keys == 1, "upgraded database did not count key presses");
}

void remembers_games() {
  TemporaryDirectory directory;
  {
    DatabaseManager manager(directory.databasePath());
    manager.setGame("413150", {"Stardew Valley", false});
    manager.setGame("413150", {"Stardew Valley", true});
    manager.setGame("365450", {"Hacknet", false});
    manager.setGame("1", {"", true});
    manager.removeGame("1");
    manager.reset();
  }

  const DatabaseManager manager(directory.databasePath());
  const auto &games = manager.games();
  require(games.size() == 2, "wrong games were stored");
  require(games.at("413150").isGame &&
              games.at("413150").name == "Stardew Valley",
          "changed decision was not stored");
  require(!games.at("365450").isGame, "ignored game was not stored");
}

}

int main() {
  sums_hourly_counts_inside_a_range();
  counts_key_presses_apart_from_chars();
  sums_independent_summary_windows();
  ignores_zero_counts();
  discards_flushed_and_pending_counts_on_reset();
  upgrades_released_database();
  remembers_games();
}
