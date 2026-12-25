// SPDX-License-Identifier: MIT

#include "core/database_manager.h"

#include "test_support.h"

namespace {

using inputcounter::DatabaseManager;
using inputcounter::hourStartOf;
using inputcounter::test::require;
using inputcounter::test::TemporaryDirectory;

void aggregates_counts_by_hour() {
  TemporaryDirectory directory;
  DatabaseManager manager(directory.databasePath());

  manager.recordChars(3599, 2);
  manager.recordChars(3601, 3);
  manager.recordChars(3610, 4);
  manager.flush();

  const auto rows = manager.hourlyBetween(0, 2 * 60 * 60);
  require(rows.size() == 2, "counts were not split into hourly buckets");
  require(rows[0].hour == 0 && rows[0].chars == 2,
          "first hourly bucket was incorrect");
  require(rows[1].hour == 3600 && rows[1].chars == 7,
          "second hourly bucket was not aggregated");
}

void flushes_each_count_once() {
  TemporaryDirectory directory;
  DatabaseManager manager(directory.databasePath());

  manager.recordChars(3600, 5);
  manager.flush();
  manager.flush();

  require(manager.summary(0, 0, 0).total == 5,
          "a persisted count was flushed twice");
}

void ignores_zero_counts() {
  TemporaryDirectory directory;
  DatabaseManager manager(directory.databasePath());

  manager.recordChars(3600, 0);
  manager.flush();

  require(manager.hourlyBetween(0, 2 * 60 * 60).empty(),
          "zero count created an hourly bucket");
}

void rounds_pre_epoch_timestamps_down() {
  require(hourStartOf(-1) == -3600,
          "pre-epoch timestamp was rounded toward zero");
  require(hourStartOf(-3600) == -3600,
          "aligned pre-epoch timestamp changed hour");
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
  aggregates_counts_by_hour();
  flushes_each_count_once();
  ignores_zero_counts();
  rounds_pre_epoch_timestamps_down();
  remembers_games();
}
