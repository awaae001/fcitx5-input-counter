// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_DB_H
#define FCITX5_INPUT_COUNTER_IC_DB_H

#include <cstdint>
#include <memory>
#include <string>

struct sqlite3;
struct sqlite3_stmt;

namespace inputcounter {

class Database final {
public:
  explicit Database(const std::string &path);

  void exec(const char *sql);

private:
  friend class Statement;
  struct Close {
    void operator()(sqlite3 *db) const;
  };

  std::unique_ptr<sqlite3, Close> db_;
};

/// A prepared statement; it must not outlive its Database.
class Statement final {
public:
  Statement(Database &database, const char *sql);

  void bindInt64(int index, std::int64_t value);
  void bindText(int index, const std::string &value);
  bool step();
  void reset() noexcept;

  /// SQLite converts NULL to zero; use columnIsNull to distinguish them.
  std::int64_t columnInt64(int index) const;
  std::string columnText(int index) const;
  bool columnIsNull(int index) const;

private:
  struct Finalize {
    void operator()(sqlite3_stmt *stmt) const;
  };

  sqlite3 *db_;
  std::unique_ptr<sqlite3_stmt, Finalize> stmt_;
};

}

#endif
