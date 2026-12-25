// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_DATA_SESSION_H
#define FCITX5_INPUT_COUNTER_VIEWER_DATA_SESSION_H

#include <optional>

#include "viewer/data/chart_range.h"
#include "viewer/data/statistics_client.h"

namespace inputcounter {

class Session final : public QObject {
  Q_OBJECT

public:
  explicit Session(QObject *parent = nullptr);

  StatisticsClient &client() { return client_; }
  void refresh(ChartPage page, const std::optional<ChartRange> &customRange);
  void reset();
  bool canReset() const { return !busy_ && available_; }

signals:
  void stateChanged(bool busy, bool available);
  void snapshotReady(ChartPage page, const Snapshot &snapshot);
  void unavailable(const QString &error);
  void resetFailed(const QString &error);
  void cleared();

private:
  struct Selection {
    ChartPage page = ChartPage::Last24Hours;
    std::optional<ChartRange> customRange;
  };

  void load(Selection selection);
  void finish(bool available);

  StatisticsClient client_;
  Selection selection_;
  bool busy_ = false;
  bool available_ = false;
  bool refreshQueued_ = false;
};

}

#endif
