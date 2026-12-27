// SPDX-License-Identifier: MIT

#include "addon/core/database/ic_db.h"

#include <cstddef>
#include <stdexcept>

#include <sqlite3.h>

namespace inputcounter {

namespace {

void check(sqlite3 *db, int rc, int expected = SQLITE_OK) {
  if (rc != expected) {
    throw std::runtime_error(sqlite3_errmsg(db));
  }
}

}

void Database::Close::operator()(sqlite3 *db) const { sqlite3_close(db); }

Database::Database(const std::string &path) {
  sqlite3 *db = nullptr;
  const auto rc = sqlite3_open_v2(path.c_str(), &db,
                                  SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE |
                                      SQLITE_OPEN_NOMUTEX,
                                  nullptr);
  db_.reset(db);
  check(db, rc);
  exec("PRAGMA busy_timeout = 2000");
  exec("PRAGMA journal_mode = WAL");
  exec("PRAGMA synchronous = NORMAL");
}

void Database::exec(const char *sql) {
  check(db_.get(), sqlite3_exec(db_.get(), sql, nullptr, nullptr, nullptr));
}

void Statement::Finalize::operator()(sqlite3_stmt *stmt) const {
  sqlite3_finalize(stmt);
}

Statement::Statement(Database &database, const char *sql)
    : db_(database.db_.get()) {
  sqlite3_stmt *statement = nullptr;
  check(db_, sqlite3_prepare_v2(db_, sql, -1, &statement, nullptr));
  stmt_.reset(statement);
}

void Statement::bindInt64(int index, std::int64_t value) {
  sqlite3_bind_int64(stmt_.get(), index, value);
}

void Statement::bindText(int index, const std::string &value) {
  sqlite3_bind_text(stmt_.get(), index, value.data(),
                    static_cast<int>(value.size()), SQLITE_TRANSIENT);
}

bool Statement::step() {
  const int rc = sqlite3_step(stmt_.get());
  if (rc != SQLITE_ROW) {
    check(db_, rc, SQLITE_DONE);
  }
  return rc == SQLITE_ROW;
}

void Statement::reset() noexcept { sqlite3_reset(stmt_.get()); }

std::int64_t Statement::columnInt64(int index) const {
  return sqlite3_column_int64(stmt_.get(), index);
}

std::string Statement::columnText(int index) const {
  const auto *text = sqlite3_column_text(stmt_.get(), index);
  return {reinterpret_cast<const char *>(text),
          static_cast<std::size_t>(sqlite3_column_bytes(stmt_.get(), index))};
}

bool Statement::columnIsNull(int index) const {
  return sqlite3_column_type(stmt_.get(), index) == SQLITE_NULL;
}

}
