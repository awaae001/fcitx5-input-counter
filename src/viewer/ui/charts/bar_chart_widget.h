// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_CHARTS_BAR_CHART_WIDGET_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_CHARTS_BAR_CHART_WIDGET_H

#include <QRectF>
#include <QSize>
#include <QWidget>

#include "viewer/data/chart_query.h"

namespace inputcounter {

class BarChartWidget final : public QWidget {
  Q_OBJECT

public:
  explicit BarChartWidget(QWidget *parent = nullptr);

  void setData(ChartBars data);

  QSize minimumSizeHint() const override { return {360, 200}; }

protected:
  void paintEvent(QPaintEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void leaveEvent(QEvent *event) override;

private:
  ChartBars data_;
  double axisMax_ = 0.0;
  int hoverIndex_ = -1;
  QRectF plotRect_;
  double slotWidth_ = 0.0;
};

}

#endif
