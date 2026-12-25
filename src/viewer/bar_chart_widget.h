// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_BAR_CHART_WIDGET_H
#define FCITX5_INPUT_COUNTER_VIEWER_BAR_CHART_WIDGET_H

//! Bar chart widget used by the statistics viewer.

#include <QRectF>
#include <QSize>
#include <QWidget>

#include "viewer/statistics_snapshot.h"

namespace inputcounter {

/// Paints labeled vertical bars for hourly or daily totals.
class BarChartWidget final : public QWidget {
  Q_OBJECT

public:
  explicit BarChartWidget(QWidget *parent = nullptr);

  /// Replaces the displayed bars and schedules a repaint.
  void setData(ChartBars data);

  QSize minimumSizeHint() const override { return {360, 200}; }

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;

private:
  ChartBars data_;
  int hoverIndex_ = -1;
  // Last painted plot geometry, reused for hover hit-testing.
  QRectF plotRect_;
  double slotWidth_ = 0.0;
};

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_VIEWER_BAR_CHART_WIDGET_H
