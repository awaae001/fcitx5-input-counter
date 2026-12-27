// SPDX-License-Identifier: MIT

#include "core/database_manager.h"

#include <cstddef>
#include <stdexcept>

#include <fcitx-utils/fs.h>
#include <fcitx-utils/standardpaths.h>

#include "embedded_sql.h"

namespace inputcounter {

namespace {

void check(sqlite3 *db, int rc, int expected = SQLITE_OK) {
  if (rc != expected) {
    throw std::runtime_error(sqlite3_errmsg(db));
  }
}

class Statement {
public:
  Statement(sqlite3 *db, const char *sql) : db_(db) {
    sqlite3_stmt *statement = nullptr;
    check(db_, sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr));
    stmt_.reset(statement);
  }

  void bindInt64(int index, std::int64_t value) {
    sqlite3_bind_int64(stmt_.get(), index, value);
  }

  void bindText(int index, const std::string &value) {
    sqlite3_bind_text(stmt_.get(), index, value.data(),
                      static_cast<int>(value.size()), SQLITE_TRANSIENT);
  }

  bool step() {
    const int rc = sqlite3_step(stmt_.get());
    if (rc != SQLITE_ROW) {
      check(db_, rc, SQLITE_DONE);
    }
    return rc == SQLITE_ROW;
  }

  std::int64_t columnInt64(int index) const {
    return sqlite3_column_int64(stmt_.get(), index);
  }

  std::uint64_t columnCount(int index) const {
    return static_cast<std::uint64_t>(columnInt64(index));
  }

  std::string columnText(int index) const {
    const auto *text = sqlite3_column_text(stmt_.get(), index);
    return {reinterpret_cast<const char *>(text),
            static_cast<std::size_t>(sqlite3_column_bytes(stmt_.get(), index))};
  }

  bool columnIsNull(int index) const {
    return sqlite3_column_type(stmt_.get(), index) == SQLITE_NULL;
  }

private:
  sqlite3 *db_;
  fcitx::UniqueCPtr<sqlite3_stmt, sqlite3_finalize> stmt_;
};

void execSql(sqlite3 *db, const char *sql) {
  check(db, sqlite3_exec(db, sql, nullptr, nullptr, nullptr));
}

std::string defaultDatabasePath() {
  auto base = fcitx::StandardPaths::global().userDirectory(
                  fcitx::StandardPathsType::Data) /
              "fcitx5/input-counter";
  fcitx::fs::makePath(base);
  return (base / "stats.db").string();
}

}

DatabaseManager::DatabaseManager() : DatabaseManager(defaultDatabasePath()) {}

DatabaseManager::DatabaseManager(const std::string &path) {
  sqlite3 *db = nullptr;
  const auto rc = sqlite3_open_v2(path.c_str(), &db,
                                  SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                                      SQLITE_OPEN_NOMUTEX,
                                  nullptr);
  db_.reset(db);
  check(db, rc);
  execSql(db, "PRAGMA busy_timeout = 2000");
  execSql(db, "PRAGMA journal_mode = WAL");
  execSql(db, "PRAGMA synchronous = NORMAL");
  execSql(db, kSchemaSql);

  Statement stmt(db, "SELECT app_id, name, is_game FROM games");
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
        db_.get(),
        "INSERT INTO stats(hour, chars, keys) VALUES(?1, ?2, ?3) "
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
  Statement stmt(db_.get(),
                 "SELECT COALESCE(SUM(chars), 0), "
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
      stmt.columnCount(0),
      stmt.columnCount(1),
      stmt.columnCount(2),
      stmt.columnCount(3),
      hasData,
      hasData ? stmt.columnInt64(4) : 0,
  };
}

InputCounts DatabaseManager::countsBetween(std::int64_t start,
                                           std::int64_t end) {
  flush();
  Statement stmt(
      db_.get(),
      "SELECT COALESCE(SUM(chars), 0), COALESCE(SUM(keys), 0) FROM stats "
      "WHERE hour >= ?1 AND hour < ?2");
  stmt.bindInt64(1, start);
  stmt.bindInt64(2, end);
  stmt.step();
  return {stmt.columnCount(0), stmt.columnCount(1)};
}

void DatabaseManager::reset() {
  // Delete durable state first so a failed DELETE leaves pending data intact.
  execSql(db_.get(), "DELETE FROM stats");
  pending_.clear();
}

void DatabaseManager::setGame(const std::string &id, const GameRecord &game) {
  Statement stmt(db_.get(),
                 "INSERT OR REPLACE INTO games(app_id, name, is_game) "
                 "VALUES(?1, ?2, ?3)");
  stmt.bindText(1, id);
  stmt.bindText(2, game.name);
  stmt.bindInt64(3, game.isGame ? 1 : 0);
  stmt.step();
  games_.insert_or_assign(id, game);
}

void DatabaseManager::removeGame(const std::string &id) {
  Statement stmt(db_.get(), "DELETE FROM games WHERE app_id = ?1");
  stmt.bindText(1, id);
  stmt.step();
  games_.erase(id);
}

}
