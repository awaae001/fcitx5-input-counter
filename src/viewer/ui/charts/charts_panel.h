// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_CHARTS_CHARTS_PANEL_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_CHARTS_CHARTS_PANEL_H

#include <optional>

#include <QWidget>

#include "viewer/data/chart_query.h"
#include "viewer/data/chart_range.h"

class QPushButton;
class QStackedWidget;
class QTabBar;

namespace inputcounter {

class BarChartWidget;

class ChartsPanel final : public QWidget {
  Q_OBJECT

public:
  explicit ChartsPanel(QWidget *parent = nullptr);

  ChartPage currentPage() const;
  const std::optional<ChartRange> &customRange() const { return customRange_; }

  void showBars(ChartPage page, const ChartBars &bars);
  void clear();

signals:
  void selectionChanged();

private:
  void selectTab(int index);
  void editCustomRange();
  void showPage(ChartPage page);
  BarChartWidget *chartAt(int index) const;

  QTabBar *tabs_;
  QPushButton *customButton_;
  QStackedWidget *stack_;
  std::optional<ChartRange> customRange_;
};

}

#endif
