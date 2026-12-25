// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_STATISTICS_CLIENT_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_STATISTICS_CLIENT_H

#include <cstdint>
#include <functional>
#include <variant>
#include <vector>

#include <QObject>
#include <QString>

#include "common/game_types.h"
#include "common/statistics_types.h"
#include "viewer/data/chart_query.h"

namespace inputcounter {

using SummaryResult = std::variant<StatisticsSummary, QString>;

using BucketResult = std::variant<std::vector<std::uint64_t>, QString>;

using GamesResult = std::variant<GameRecords, QString>;

using ActionResult = std::variant<std::monostate, QString>;

class StatisticsClient final : public QObject {
public:
  explicit StatisticsClient(QObject *parent = nullptr);

  void getSummary(const SummaryQuery &summary,
                  std::function<void(SummaryResult)> callback);

  void getBucketCounts(const std::vector<TimeRange> &ranges,
                       std::function<void(BucketResult)> callback);

  void reset(std::function<void(ActionResult)> callback);

  void getGames(std::function<void(GamesResult)> callback);

  void setGame(const QString &id, bool isGame,
               std::function<void(ActionResult)> callback);

  void removeGame(const QString &id,
                  std::function<void(ActionResult)> callback);
};

}

#endif
