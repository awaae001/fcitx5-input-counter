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

  require(manager.countsBetween(0, 3600).chars == 2 &&
              manager.countsBetween(3600, 7200).chars == 7,
          "counts were not aggregated by hour");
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

  require(!manager.summary(0, 0, 0).hasData,
          "zero count created an hourly bucket");
}

void counts_key_presses_apart_from_chars() {
  TemporaryDirectory directory;
  DatabaseManager manager(directory.databasePath());

  manager.recordKeyPress(3600);
  manager.recordKeyPress(3601);
  manager.flush();
  manager.recordKeyPress(3602);
  manager.recordChars(3602, 2);
  manager.flush();

  const auto counts = manager.countsBetween(3600, 7200);
  require(counts.keys == 3, "key presses were miscounted");
  require(counts.chars == 2, "key presses were counted as chars");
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
  counts_key_presses_apart_from_chars();
  rounds_pre_epoch_timestamps_down();
  remembers_games();
}
