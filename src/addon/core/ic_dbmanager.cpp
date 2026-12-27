// SPDX-License-Identifier: MIT

#include "addon/core/ic_dbmanager.h"

#include <fcitx-utils/fs.h>
#include <fcitx-utils/standardpaths.h>

#include "addon/core/database/ic_migrations.h"

namespace inputcounter {

namespace {

std::string defaultDatabasePath() {
  auto base = fcitx::StandardPaths::global().userDirectory(
                  fcitx::StandardPathsType::Data) /
              "fcitx5/input-counter";
  fcitx::fs::makePath(base);
  return (base / "stats.db").string();
}

std::uint64_t countAt(const Statement &stmt, int index) {
  return static_cast<std::uint64_t>(stmt.columnInt64(index));
}

}

DatabaseManager::DatabaseManager() : DatabaseManager(defaultDatabasePath()) {}

DatabaseManager::DatabaseManager(const std::string &path) : db_(path) {
  migrate(db_);

  Statement stmt(db_, "SELECT app_id, name, is_game FROM games");
  while (stmt.step()) {
    games_.insert_or_assign(
        stmt.columnText(0),
        GameRecord{stmt.columnText(1), stmt.columnInt64(2) != 0});
  }
}

void DatabaseManager::recordChars(std::int64_t unixSeconds,
                                  std::uint64_t chars) {
  if (chars != 0) {
    pending_[hourStartOf(unixSeconds)].chars += chars;
  }
}

void DatabaseManager::recordKeyPress(std::int64_t unixSeconds) {
  ++pending_[hourStartOf(unixSeconds)].keys;
}

void DatabaseManager::flush() {
  while (!pending_.empty()) {
    const auto entry = pending_.begin();
    Statement stmt(
        db_, "INSERT INTO stats(hour, chars, keys) VALUES(?1, ?2, ?3) "
             "ON CONFLICT(hour) DO UPDATE SET chars = chars + excluded.chars, "
             "keys = keys + excluded.keys");
    stmt.bindInt64(1, entry->first);
    stmt.bindInt64(2, static_cast<std::int64_t>(entry->second.chars));
    stmt.bindInt64(3, static_cast<std::int64_t>(entry->second.keys));
    stmt.step();
    pending_.erase(entry);
  }
}

StatisticsSummary DatabaseManager::summary(std::int64_t todayStart,
                                           std::int64_t last24HoursStart,
                                           std::int64_t last7DaysStart) {
  flush();
  Statement stmt(db_, "SELECT COALESCE(SUM(chars), 0), "
                      "COALESCE(SUM(chars) FILTER (WHERE hour >= ?1), 0), "
                      "COALESCE(SUM(chars) FILTER (WHERE hour >= ?2), 0), "
                      "COALESCE(SUM(chars) FILTER (WHERE hour >= ?3), 0), "
                      "MIN(hour) FROM stats");
  stmt.bindInt64(1, hourStartOf(todayStart));
  stmt.bindInt64(2, hourStartOf(last24HoursStart));
  stmt.bindInt64(3, hourStartOf(last7DaysStart));
  stmt.step();
  const bool hasData = !stmt.columnIsNull(4);
  return {
      countAt(stmt, 0), countAt(stmt, 1), countAt(stmt, 2),
      countAt(stmt, 3), hasData,          hasData ? stmt.columnInt64(4) : 0,
  };
}

InputCounts DatabaseManager::countsBetween(std::int64_t start,
                                           std::int64_t end) {
  flush();
  Statement stmt(
      db_, "SELECT COALESCE(SUM(chars), 0), COALESCE(SUM(keys), 0) FROM stats "
           "WHERE hour >= ?1 AND hour < ?2");
  stmt.bindInt64(1, start);
  stmt.bindInt64(2, end);
  stmt.step();
  return {countAt(stmt, 0), countAt(stmt, 1)};
}

void DatabaseManager::reset() {
  // Delete durable state first so a failed DELETE leaves pending data intact.
  db_.exec("DELETE FROM stats");
  pending_.clear();
}

void DatabaseManager::setGame(const std::string &id, const GameRecord &game) {
  Statement stmt(db_, "INSERT OR REPLACE INTO games(app_id, name, is_game) "
                      "VALUES(?1, ?2, ?3)");
  stmt.bindText(1, id);
  stmt.bindText(2, game.name);
  stmt.bindInt64(3, game.isGame ? 1 : 0);
  stmt.step();
  games_.insert_or_assign(id, game);
}

void DatabaseManager::removeGame(const std::string &id) {
  Statement stmt(db_, "DELETE FROM games WHERE app_id = ?1");
  stmt.bindText(1, id);
  stmt.step();
  games_.erase(id);
}

}
