// SPDX-License-Identifier: MIT

//! Coordinates the statistics viewer window.

#include "viewer/main_window.h"

#include <memory>
#include <utility>
#include <variant>

#include <QDateTime>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QShortcut>
#include <QString>
#include <QTabBar>
#include <QTimer>

#include <fcitx-utils/i18n.h>

#include "viewer/bar_chart_widget.h"
#include "viewer/chart_range.h"
#include "viewer/custom_range_dialog.h"
#include "viewer/main_window_ui.h"
#include "viewer/statistics_client.h"
#include "viewer/statistics_snapshot.h"

namespace inputcounter {

namespace {

constexpr int kRefreshIntervalMilliseconds = 60 * 1000;

QString connectionText(const char *color, const char *text) {
  return QStringLiteral("<span style=\"color:%1\">●</span> %2")
      .arg(QString::fromLatin1(color), QString(text).toHtmlEscaped());
}

/// Builds the query for page. customRange may be null unless page is Custom.
ChartQuery chartQuery(ChartPage page, const StatisticsSummary &summary,
                      const ChartRange *customRange, std::int64_t now) {
  switch (page) {
  case ChartPage::Last24Hours:
    return last24HoursQuery(now);
  case ChartPage::Last7Days:
    return last7DaysQuery(now);
  case ChartPage::Last30Days:
    return last30DaysQuery(now);
  case ChartPage::Last12Months:
    return last12MonthsQuery(now);
  case ChartPage::AllTime:
    return summary.hasData ? allTimeQuery(summary.firstHour, now)
                           : ChartQuery{};
  case ChartPage::Custom:
    return customQuery(*customRange);
  }
  return {};
}

} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), client_(std::make_unique<StatisticsClient>()) {
  setWindowTitle(_("Input Counter"));

  ui_ = std::make_unique<MainWindowUi>(buildUi(*this));
  clearDisplay();
  setUnavailable();

  connect(&ui_->refreshButton, &QPushButton::clicked, this,
          &MainWindow::refresh);
  connect(&ui_->refreshShortcut, &QShortcut::activated, this,
          &MainWindow::refresh);
  connect(&ui_->clearButton, &QPushButton::clicked, this,
          &MainWindow::confirmReset);
  connect(&ui_->charts.customButton, &QPushButton::clicked, this,
          &MainWindow::editCustomRange);
  connect(&ui_->charts.tabs, &QTabBar::currentChanged, this,
          &MainWindow::showTab);
  // Leaving the custom chart for the still-current tab changes no index.
  connect(&ui_->charts.tabs, &QTabBar::tabBarClicked, this,
          &MainWindow::showTab);

  auto *timer = new QTimer(this);
  timer->setInterval(kRefreshIntervalMilliseconds);
  connect(timer, &QTimer::timeout, this, &MainWindow::refresh);
  timer->start();

  refresh();
}

MainWindow::~MainWindow() = default;

void MainWindow::refresh() {
  if (operationPending_) {
    refreshQueued_ = true;
    return;
  }

  operationPending_ = true;
  setBusy(true);
  const auto now = QDateTime::currentSecsSinceEpoch();
  client_->getSummary(summaryQuery(now), [this, now](SummaryResult result) {
    if (const auto *error = std::get_if<QString>(&result)) {
      setUnavailable(*error);
      finishOperation();
      return;
    }

    const auto summary = std::get<StatisticsSummary>(result);
    auto query =
        chartQuery(ui_->charts.currentPage(), summary, customRange_.get(), now);
    const auto queryRanges = ranges(query);
    client_->getBucketCounts(queryRanges, [this, summary,
                                           query = std::move(query),
                                           chart = &ui_->charts.currentChart()](
                                              BucketResult bucketResult) {
      if (const auto *error = std::get_if<QString>(&bucketResult)) {
        setUnavailable(*error);
        finishOperation();
        return;
      }

      chart->setData(
          makeBars(query, std::get<std::vector<std::uint64_t>>(bucketResult)));

      const auto &overview = ui_->overview;
      overview.total.setText(format(summary.total));
      overview.today.setText(format(summary.today));
      overview.last24Hours.setText(format(summary.last24Hours));
      overview.last7Days.setText(format(summary.last7Days));
      available_ = true;
      ui_->unavailableLabel.hide();
      ui_->connectionLabel.setText(connectionText("#2e7d32", _("Connected")));
      hasSnapshot_ = true;
      finishOperation();
    });
  });
}

void MainWindow::showTab(int index) {
  const auto page = static_cast<ChartPage>(index);
  if (index < 0 || page == ui_->charts.currentPage()) {
    return;
  }
  ui_->charts.showPage(page);
  refresh();
}

void MainWindow::editCustomRange() {
  auto selected = chooseCustomRange(*this, customRange_.get());
  if (!selected.has_value()) {
    // Undo the toggle caused by the click.
    ui_->charts.customButton.setChecked(ui_->charts.currentPage() ==
                                        ChartPage::Custom);
    return;
  }

  customRange_ = std::make_unique<ChartRange>(std::move(selected).value());
  ui_->charts.showPage(ChartPage::Custom);
  refresh();
}

void MainWindow::confirmReset() {
  if (operationPending_ || !available_) {
    return;
  }
  const auto choice = QMessageBox::question(
      this, _("Clear all statistics"),
      _("This permanently deletes all recorded input statistics. "
        "Continue?"));
  if (choice != QMessageBox::Yes) {
    return;
  }

  operationPending_ = true;
  setBusy(true);
  client_->reset([this](ResetResult result) {
    if (const auto *error = std::get_if<QString>(&result)) {
      QMessageBox::warning(
          this, _("Clear all statistics"),
          QString(_("Failed to clear statistics: %1")).arg(*error));
      setUnavailable();
      finishOperation();
      return;
    }

    clearDisplay();
    finishOperation();
    refresh();
  });
}

void MainWindow::setBusy(bool busy) {
  ui_->refreshButton.setEnabled(!busy);
  ui_->clearButton.setEnabled(!busy && available_);
}

void MainWindow::setUnavailable(const QString &error) {
  available_ = false;
  ui_->unavailableLabel.setText(
      error.isEmpty() ? QString(_("Data unavailable"))
                      : QString(_("Failed to read statistics: %1")).arg(error));
  ui_->unavailableLabel.show();
  ui_->connectionLabel.setText(
      connectionText("#c62828", _("Data unavailable")));
  if (!hasSnapshot_) {
    clearDisplay();
  }
}

void MainWindow::finishOperation() {
  operationPending_ = false;
  setBusy(false);
  if (refreshQueued_) {
    refreshQueued_ = false;
    QTimer::singleShot(0, this, &MainWindow::refresh);
  }
}

void MainWindow::clearDisplay() {
  hasSnapshot_ = false;
  const auto &overview = ui_->overview;
  for (auto *value : {&overview.total, &overview.today, &overview.last24Hours,
                      &overview.last7Days}) {
    value->setText(QStringLiteral("—"));
  }
  for (auto *chart : ui_->charts.pages) {
    chart->setData({});
  }
}

} // namespace inputcounter
