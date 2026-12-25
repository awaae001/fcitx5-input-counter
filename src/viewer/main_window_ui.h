// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_UI_H
#define FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_UI_H

#include <array>

class QLabel;
class QMainWindow;
class QPushButton;
class QShortcut;
class QStackedWidget;
class QTabBar;
class QWidget;

namespace inputcounter {

class BarChartWidget;

enum class ChartPage {
  Last24Hours,
  Last7Days,
  Last30Days,
  Last12Months,
  AllTime,
  Custom,
};
inline constexpr int kChartPages = 6;

struct OverviewUi final {
  QWidget &widget;
  QLabel &total;
  QLabel &today;
  QLabel &last24Hours;
  QLabel &last7Days;
};

struct ChartsUi final {
  QWidget &widget;
  QTabBar &tabs;
  QPushButton &customButton;
  QStackedWidget &stack;
  std::array<BarChartWidget *, kChartPages> pages;

  ChartPage currentPage() const;
  BarChartWidget &currentChart() const;
  void showPage(ChartPage page) const;
};

struct MainWindowUi final {
  OverviewUi overview;
  ChartsUi charts;
  QLabel &unavailableLabel;
  QLabel &connectionLabel;
  QPushButton &refreshButton;
  QPushButton &gamesButton;
  QPushButton &clearButton;
  QShortcut &refreshShortcut;
};

MainWindowUi buildUi(QMainWindow &window);

}

#endif
