// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_STATISTICS_TYPES_H
#define FCITX5_INPUT_COUNTER_STATISTICS_TYPES_H

#include <cstddef>
#include <cstdint>

namespace inputcounter {

inline constexpr std::size_t kMaximumStatisticsBuckets = 512;

constexpr std::int64_t hourStartOf(std::int64_t unixSeconds) {
  const auto remainder = unixSeconds % 3600;
  return unixSeconds - remainder - (remainder < 0 ? 3600 : 0);
}

struct TimeRange final {
  std::int64_t start;
  std::int64_t end;
};

struct InputCounts final {
  std::uint64_t chars = 0;
  std::uint64_t keys = 0;
};

struct StatisticsSummary final {
  std::uint64_t total;
  std::uint64_t today;
  std::uint64_t last24Hours;
  std::uint64_t last7Days;
  bool hasData;
  std::int64_t firstHour;
};

}

#endif
