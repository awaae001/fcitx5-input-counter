// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_DBUS_SERVICE_H
#define FCITX5_INPUT_COUNTER_DBUS_SERVICE_H

#include <cstdint>
#include <string>
#include <tuple>
#include <vector>

#include <fcitx-utils/dbus/objectvtable.h>

namespace inputcounter {

class DatabaseManager;

class DBusService final : public fcitx::dbus::ObjectVTable<DBusService> {
public:
  explicit DBusService(DatabaseManager &database) noexcept
      : database_(database) {}

private:
  using Bucket = fcitx::dbus::DBusStruct<std::int64_t, std::int64_t>;
  using Counts = fcitx::dbus::DBusStruct<std::uint64_t, std::uint64_t>;
  using Summary = std::tuple<std::uint64_t, std::uint64_t, std::uint64_t,
                             std::uint64_t, bool, std::int64_t>;

  using Game = fcitx::dbus::DBusStruct<std::string, std::string, bool>;

  Summary getSummary(std::int64_t todayStart, std::int64_t last24HoursStart,
                     std::int64_t last7DaysStart);
  std::vector<Counts> getBucketCounts(const std::vector<Bucket> &buckets);
  void reset();
  std::vector<Game> getGames();
  void setGame(const std::string &id, bool isGame);
  void removeGame(const std::string &id);

  FCITX_OBJECT_VTABLE_METHOD(getSummary, "GetSummary", "xxx", "ttttbx");
  FCITX_OBJECT_VTABLE_METHOD(getBucketCounts, "GetBucketCounts", "a(xx)",
                             "a(tt)");
  FCITX_OBJECT_VTABLE_METHOD(reset, "Reset", "", "");
  FCITX_OBJECT_VTABLE_METHOD(getGames, "GetGames", "", "a(ssb)");
  FCITX_OBJECT_VTABLE_METHOD(setGame, "SetGame", "sb", "");
  FCITX_OBJECT_VTABLE_METHOD(removeGame, "RemoveGame", "s", "");

  DatabaseManager &database_;
};

}

#endif
