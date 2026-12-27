// SPDX-License-Identifier: MIT

#include "addon/core/database/ic_migrations.h"

#include <cstdint>

#include "ic_sql.h"

namespace inputcounter {

Database openStatsDatabase(const std::string &path) {
  Database db(path);
  // Not PRAGMA user_version: releases up to 0.3.1 overwrite it on every start.
  db.exec("CREATE TABLE IF NOT EXISTS schema_migrations("
          "version INTEGER PRIMARY KEY, "
          "applied_at INTEGER NOT NULL DEFAULT (unixepoch()))");
  const auto applied = [&] {
    Statement stmt(db, "SELECT MAX(version) FROM schema_migrations");
    stmt.step();
    return stmt.columnInt64(0);
  }();
  std::int64_t version = 0;
  for (const char *sql : kMigrations) {
    if (++version <= applied) {
      continue;
    }
    db.exec("BEGIN IMMEDIATE");
    db.exec(sql);
    Statement stmt(db, "INSERT INTO schema_migrations(version) VALUES(?1)");
    stmt.bindInt64(1, version);
    stmt.step();
    db.exec("COMMIT");
  }
  return db;
}

}
