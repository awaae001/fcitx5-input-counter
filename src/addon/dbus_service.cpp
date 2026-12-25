// SPDX-License-Identifier: MIT

//! Implements the addon's versioned D-Bus statistics interface.

#include "addon/dbus_service.h"

#include <exception>

#include <fcitx-utils/dbus/objectvtable.h>

#include "common/dbus_protocol.h"
#include "core/statistics_backend.h"

namespace inputcounter {

namespace {
template <typename Function> auto translateErrors(Function &&function) {
  try {
    return function();
  } catch (const std::exception &error) {
    throw fcitx::dbus::MethodCallError(dbus::kUnavailableError, error.what());
  }
}

} // namespace

DBusService::Summary DBusService::getSummary(std::int64_t todayStart,
                                             std::int64_t last24HoursStart,
                                             std::int64_t last7DaysStart) {
  return translateErrors([this, todayStart, last24HoursStart, last7DaysStart] {
    const auto result =
        backend_.summary(todayStart, last24HoursStart, last7DaysStart);
    return Summary{result.total,     result.today,   result.last24Hours,
                   result.last7Days, result.hasData, result.firstHour};
  });
}

std::vector<std::uint64_t>
DBusService::getBucketCounts(const std::vector<Bucket> &buckets) {
  return translateErrors([this, &buckets] {
    std::vector<TimeRange> ranges;
    ranges.reserve(buckets.size());
    for (const auto &bucket : buckets) {
      const auto &[start, end] = bucket.data();
      ranges.push_back({start, end});
    }
    return backend_.bucketCounts(ranges);
  });
}

void DBusService::reset() {
  translateErrors([this] { backend_.reset(); });
}

} // namespace inputcounter
