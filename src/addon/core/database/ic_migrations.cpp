// SPDX-License-Identifier: MIT

#include "addon/core/database/ic_migrations.h"

#include <cstdint>

#include "addon/core/database/ic_db.h"
#include "ic_sql.h"

namespace inputcounter {

namespace {

std::int64_t appliedVersion(Database &database) {
  Statement stmt(database,
                 "SELECT COALESCE(MAX(version), 0) FROM schema_migrations");
  stmt.step();
  return stmt.columnInt64(0);
}

void apply(Database &database, std::int64_t version, const char *sql) {
  database.exec("BEGIN IMMEDIATE");
  database.exec(sql);
  Statement stmt(database, "INSERT INTO schema_migrations(version) VALUES(?1)");
  stmt.bindInt64(1, version);
  stmt.step();
  database.exec("COMMIT");
}

}

void migrate(Database &database) {
  // Not PRAGMA user_version: releases up to 0.3.1 overwrite it on every start.
  database.exec("CREATE TABLE IF NOT EXISTS schema_migrations("
                "version INTEGER PRIMARY KEY, "
                "applied_at INTEGER NOT NULL DEFAULT (unixepoch()))");
  const auto applied = appliedVersion(database);
  std::int64_t version = 0;
  for (const char *sql : kMigrations) {
    if (++version > applied) {
      apply(database, version, sql);
    }
  }
}

}
