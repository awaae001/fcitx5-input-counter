// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_DBUS_SERVICE_H
#define FCITX5_INPUT_COUNTER_DBUS_SERVICE_H

#include <cstdint>
#include <tuple>
#include <vector>

#include <fcitx-utils/dbus/objectvtable.h>

namespace inputcounter {

class StatisticsBackend;

class DBusService final : public fcitx::dbus::ObjectVTable<DBusService> {
public:
  explicit DBusService(StatisticsBackend &backend) noexcept
      : backend_(backend) {}

private:
  using Bucket = fcitx::dbus::DBusStruct<std::int64_t, std::int64_t>;
  using Summary = std::tuple<std::uint64_t, std::uint64_t, std::uint64_t,
                             std::uint64_t, bool, std::int64_t>;

  Summary getSummary(std::int64_t todayStart, std::int64_t last24HoursStart,
                     std::int64_t last7DaysStart);
  std::vector<std::uint64_t>
  getBucketCounts(const std::vector<Bucket> &buckets);
  void reset();

  FCITX_OBJECT_VTABLE_METHOD(getSummary, "GetSummary", "xxx", "ttttbx");
  FCITX_OBJECT_VTABLE_METHOD(getBucketCounts, "GetBucketCounts", "a(xx)", "at");
  FCITX_OBJECT_VTABLE_METHOD(reset, "Reset", "", "");

  StatisticsBackend &backend_;
};

}

#endif
