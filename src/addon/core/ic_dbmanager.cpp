// SPDX-License-Identifier: MIT

#include "addon/core/ic_dbmanager.h"

#include <memory>
#include <utility>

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

struct ResetStatement final {
  void operator()(Statement *stmt) const noexcept { stmt->reset(); }
};

}

DatabaseManager::DatabaseManager() : DatabaseManager(defaultDatabasePath()) {}

DatabaseManager::DatabaseManager(const std::string &path)
    : db_(openStatsDatabase(path)),
      bucket_(db_, "SELECT SUM(chars), SUM(keys) FROM stats "
                   "WHERE hour >= ?1 AND hour < ?2") {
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
  Statement stmt(db_, "SELECT SUM(chars), "
                      "SUM(chars) FILTER (WHERE hour >= ?1), "
                      "SUM(chars) FILTER (WHERE hour >= ?2), "
                      "SUM(chars) FILTER (WHERE hour >= ?3), "
                      "MIN(hour) FROM stats");
  stmt.bindInt64(1, hourStartOf(todayStart));
  stmt.bindInt64(2, hourStartOf(last24HoursStart));
  stmt.bindInt64(3, hourStartOf(last7DaysStart));
  stmt.step();
  return {countAt(stmt, 0), countAt(stmt, 1),      countAt(stmt, 2),
          countAt(stmt, 3), !stmt.columnIsNull(4), stmt.columnInt64(4)};
}

InputCounts DatabaseManager::countsBetween(std::int64_t start,
                                           std::int64_t end) {
  flush();
  const std::unique_ptr<Statement, ResetStatement> release(&bucket_);
  bucket_.bindInt64(1, start);
  bucket_.bindInt64(2, end);
  bucket_.step();
  return {countAt(bucket_, 0), countAt(bucket_, 1)};
}

void DatabaseManager::reset() {
  // Delete durable state first so a failed DELETE leaves pending data intact.
  db_.exec("DELETE FROM stats");
  pending_.clear();
}

void DatabaseManager::setGame(const std::string &id, GameRecord game) {
  Statement stmt(db_, "INSERT OR REPLACE INTO games(app_id, name, is_game) "
                      "VALUES(?1, ?2, ?3)");
  stmt.bindText(1, id);
  stmt.bindText(2, game.name);
  stmt.bindInt64(3, game.isGame ? 1 : 0);
  stmt.step();
  games_.insert_or_assign(id, std::move(game));
}

void DatabaseManager::removeGame(const std::string &id) {
  Statement stmt(db_, "DELETE FROM games WHERE app_id = ?1");
  stmt.bindText(1, id);
  stmt.step();
  games_.erase(id);
}

}
