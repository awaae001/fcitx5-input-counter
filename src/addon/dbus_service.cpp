// SPDX-License-Identifier: MIT

#include "addon/dbus_service.h"

#include <exception>
#include <stdexcept>

#include <fcitx-utils/dbus/objectvtable.h>

#include "addon/core/ic_dbmanager.h"
#include "common/dbus_protocol.h"

namespace inputcounter {

namespace {
template <typename Function> auto translateErrors(Function &&function) {
  try {
    return function();
  } catch (const std::exception &error) {
    throw fcitx::dbus::MethodCallError(dbus::kUnavailableError, error.what());
  }
}

}

DBusService::Summary DBusService::getSummary(std::int64_t todayStart,
                                             std::int64_t last24HoursStart,
                                             std::int64_t last7DaysStart) {
  return translateErrors([this, todayStart, last24HoursStart, last7DaysStart] {
    const auto result =
        database_.summary(todayStart, last24HoursStart, last7DaysStart);
    return Summary{result.total,     result.today,   result.last24Hours,
                   result.last7Days, result.hasData, result.firstHour};
  });
}

std::vector<DBusService::Counts>
DBusService::getBucketCounts(const std::vector<Bucket> &buckets) {
  return translateErrors([this, &buckets] {
    if (buckets.size() > kMaximumStatisticsBuckets) {
      throw std::invalid_argument("too many statistics buckets");
    }
    std::vector<Counts> counts;
    counts.reserve(buckets.size());
    for (const auto &bucket : buckets) {
      const auto &[start, end] = bucket.data();
      const auto [chars, keys] = database_.countsBetween(start, end);
      counts.emplace_back(chars, keys);
    }
    return counts;
  });
}

void DBusService::reset() {
  translateErrors([this] { database_.reset(); });
}

std::vector<DBusService::Game> DBusService::getGames() {
  std::vector<Game> result;
  result.reserve(database_.games().size());
  for (const auto &[id, game] : database_.games()) {
    result.emplace_back(id, game.name, game.isGame);
  }
  return result;
}

void DBusService::setGame(const std::string &id, bool isGame) {
  translateErrors([this, &id, isGame] {
    database_.setGame(id, {database_.games().at(id).name, isGame});
  });
}

void DBusService::removeGame(const std::string &id) {
  translateErrors([this, &id] { database_.removeGame(id); });
}

}
