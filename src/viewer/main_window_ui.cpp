// SPDX-License-Identifier: MIT

#include "viewer/main_window_ui.h"

#include <algorithm>
#include <cstddef>

#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QMainWindow>
#include <QPushButton>
#include <QShortcut>
#include <QStackedWidget>
#include <QStatusBar>
#include <QStyle>
#include <QTabBar>
#include <QVBoxLayout>
#include <QWidget>

#include <fcitx-utils/i18n.h>

#include "viewer/bar_chart_widget.h"

namespace inputcounter {

namespace {

QLabel &addValue(QVBoxLayout &layout, const char *caption) {
  if (layout.count() > 0) {
    layout.addSpacing(10);
  }
  auto *captionLabel = new QLabel(caption);
  captionLabel->setForegroundRole(QPalette::PlaceholderText);
  layout.addWidget(captionLabel);

  auto *value = new QLabel;
  auto font = value->font();
  font.setBold(true);
  value->setFont(font);
  layout.addWidget(value);
  return *value;
}

OverviewUi buildOverview(QWidget *parent) {
  auto *widget = new QWidget(parent);
  auto *layout = new QVBoxLayout(widget);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(2);
  return {*widget, addValue(*layout, _("Total")), addValue(*layout, _("Today")),
          addValue(*layout, _("Last 24 hours")),
          addValue(*layout, _("Last 7 days"))};
}

ChartsUi buildCharts(QWidget *parent) {
  auto *widget = new QWidget(parent);
  auto *layout = new QVBoxLayout(widget);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);

  auto *header = new QHBoxLayout;
  header->setContentsMargins(0, 0, 0, 0);
  auto *tabs = new QTabBar(widget);
  tabs->setDocumentMode(true);
  tabs->setDrawBase(false);
  tabs->setExpanding(false);
  for (const char *title :
       {_("Last 24 hours"), _("Last 7 days"), _("Last 30 days"),
        _("Last 12 months"), _("All time")}) {
    tabs->addTab(title);
  }

  auto *customButton = new QPushButton(_("Custom"), widget);
  customButton->setFlat(true);
  customButton->setCheckable(true);
  header->addWidget(tabs);
  header->addStretch(1);
  header->addWidget(customButton);
  layout->addLayout(header);

  auto *stack = new QStackedWidget(widget);
  layout->addWidget(stack, 1);

  ChartsUi charts{*widget, *tabs, *customButton, *stack, {}};
  for (auto *&page : charts.pages) {
    page = new BarChartWidget(stack);
    stack->addWidget(page);
  }
  return charts;
}

}

ChartPage ChartsUi::currentPage() const {
  return static_cast<ChartPage>(stack.currentIndex());
}

BarChartWidget &ChartsUi::currentChart() const {
  return *pages[static_cast<std::size_t>(stack.currentIndex())];
}

void ChartsUi::showPage(ChartPage page) const {
  const bool custom = page == ChartPage::Custom;
  if (!custom) {
    tabs.setCurrentIndex(static_cast<int>(page));
  }
  stack.setCurrentIndex(static_cast<int>(page));
  customButton.setChecked(custom);
}

MainWindowUi buildUi(QMainWindow &window) {
  auto *central = new QWidget(&window);
  auto *layout = new QHBoxLayout(central);
  layout->setContentsMargins(12, 12, 12, 12);
  layout->setSpacing(12);

  const auto overview = buildOverview(central);
  const auto charts = buildCharts(central);

  auto *refreshButton =
      new QPushButton(window.style()->standardIcon(QStyle::SP_BrowserReload),
                      _("Refresh"), central);
  const QKeySequence refreshKeys(QKeySequence::Refresh);
  refreshButton->setToolTip(refreshKeys.toString());
  auto *refreshShortcut = new QShortcut(refreshKeys, &window);

  auto *gamesButton = new QPushButton(
      QIcon::fromTheme(QStringLiteral("applications-games")), {}, central);
  if (gamesButton->icon().isNull()) {
    gamesButton->setText(QStringLiteral("G"));
  }
  gamesButton->setToolTip(_("Games"));
  gamesButton->setAccessibleName(_("Games"));

  auto *clearButton =
      new QPushButton(window.style()->standardIcon(QStyle::SP_TrashIcon),
                      _("Clear all"), central);

  const auto side = clearButton->sizeHint().height();
  gamesButton->setFixedSize(side, side);

  auto *unavailableLabel = new QLabel(_("Data unavailable"), central);
  unavailableLabel->setForegroundRole(QPalette::PlaceholderText);
  unavailableLabel->setTextFormat(Qt::PlainText);
  unavailableLabel->setWordWrap(true);

  auto *connectionLabel = new QLabel(&window);
  window.statusBar()->addPermanentWidget(connectionLabel);

  auto *sidePanel = new QVBoxLayout;
  sidePanel->setSpacing(10);
  sidePanel->addWidget(&overview.widget);
  sidePanel->addWidget(unavailableLabel);
  sidePanel->addStretch(1);
  sidePanel->addWidget(refreshButton);
  auto *bottomRow = new QHBoxLayout;
  bottomRow->setSpacing(6);
  bottomRow->addWidget(gamesButton);
  bottomRow->addWidget(clearButton, 1);
  sidePanel->addLayout(bottomRow);

  auto *sideWidget = new QWidget(central);
  sideWidget->setLayout(sidePanel);
  sideWidget->setMinimumWidth(2 * std::max({overview.widget.sizeHint().width(),
                                            refreshButton->sizeHint().width(),
                                            clearButton->sizeHint().width()}));
  layout->addWidget(sideWidget, 0);
  layout->addWidget(&charts.widget, 1);

  window.setCentralWidget(central);
  window.setMinimumSize(640, 360);
  window.resize(900, 400);

  return {overview,       charts,       *unavailableLabel, *connectionLabel,
          *refreshButton, *gamesButton, *clearButton,      *refreshShortcut};
}

}
