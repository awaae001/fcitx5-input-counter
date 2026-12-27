// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_STATISTICS_CLIENT_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_STATISTICS_CLIENT_H

#include <functional>
#include <variant>

#include <QList>
#include <QObject>
#include <QString>

#include "common/statistics_types.h"
#include "viewer/data/chart_query.h"

namespace inputcounter {

struct GameRow final {
  QString id;
  QString name;
  bool isGame = false;
};

using SummaryResult = std::variant<StatisticsSummary, QString>;
using BucketResult = std::variant<QList<InputCounts>, QString>;
using GamesResult = std::variant<QList<GameRow>, QString>;
using ActionResult = std::variant<std::monostate, QString>;

class StatisticsClient final : public QObject {
public:
  explicit StatisticsClient(QObject *parent = nullptr);

  void getSummary(const SummaryQuery &summary,
                  std::function<void(SummaryResult)> callback);
  void getBucketCounts(const QList<TimeRange> &ranges,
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
