// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_UI_H
#define FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_UI_H

//! Builds and names the widgets owned by the main window.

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

/// Pages of the chart stack. All but Custom share their index with a tab.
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
  /// Shows page and marks its tab or the custom button as selected.
  void showPage(ChartPage page) const;
};

struct MainWindowUi final {
  OverviewUi overview;
  ChartsUi charts;
  QLabel &unavailableLabel;
  QLabel &connectionLabel;
  QPushButton &refreshButton;
  QPushButton &clearButton;
  QShortcut &refreshShortcut;
};

/// Builds the viewer layout in window.
MainWindowUi buildUi(QMainWindow &window);

} // namespace inputcounter

#endif // FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_UI_H
