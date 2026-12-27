// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_DB_H
#define FCITX5_INPUT_COUNTER_IC_DB_H

#include <cstdint>
#include <string>

#include <sqlite3.h>

#include <fcitx-utils/misc.h>

namespace inputcounter {

class Database final {
public:
  /// Opens the database at path, creating it if it does not exist.
  explicit Database(const std::string &path);

  void exec(const char *sql);

private:
  friend class Statement;

  fcitx::UniqueCPtr<sqlite3, sqlite3_close> db_;
};

/// A prepared statement; it must not outlive its Database.
class Statement final {
public:
  Statement(Database &database, const char *sql);

  void bindInt64(int index, std::int64_t value);
  void bindText(int index, const std::string &value);
  bool step();

  std::int64_t columnInt64(int index) const;
  std::uint64_t columnCount(int index) const;
  std::string columnText(int index) const;
  bool columnIsNull(int index) const;

private:
  sqlite3 *db_;
  fcitx::UniqueCPtr<sqlite3_stmt, sqlite3_finalize> stmt_;
};

}

#endif
