// SPDX-License-Identifier: MIT

#include "viewer/ui/main_window.h"

#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QMessageBox>
#include <QShortcut>
#include <QStatusBar>
#include <QString>
#include <QTimer>

#include <fcitx-utils/i18n.h>

#include "viewer/data/session.h"
#include "viewer/ui/charts/charts_panel.h"
#include "viewer/ui/dialogs/games_dialog.h"
#include "viewer/ui/side_panel.h"

namespace inputcounter {

namespace {

constexpr int kRefreshIntervalMilliseconds = 60 * 1000;

}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), session_(new Session(this)) {
  setWindowTitle(_("Input Counter"));
  buildLayout();
  connectActions();
  connectSession();
  showConnected(false);
  refresh();
}

void MainWindow::buildLayout() {
  auto *central = new QWidget(this);
  sidePanel_ = new SidePanel(central);
  charts_ = new ChartsPanel(central);

  auto *layout = new QHBoxLayout(central);
  layout->setContentsMargins(12, 12, 12, 12);
  layout->setSpacing(12);
  layout->addWidget(sidePanel_);
  layout->addWidget(charts_, 1);

  connectionLabel_ = new QLabel(this);
  statusBar()->addPermanentWidget(connectionLabel_);

  setCentralWidget(central);
  setMinimumSize(640, 360);
  resize(900, 400);
}

void MainWindow::connectActions() {
  connect(sidePanel_, &SidePanel::refreshRequested, this, &MainWindow::refresh);
  connect(sidePanel_, &SidePanel::resetRequested, this,
          &MainWindow::confirmReset);
  connect(sidePanel_, &SidePanel::gamesRequested, this,
          [this] { GamesDialog(session_->client(), this).exec(); });
  connect(charts_, &ChartsPanel::selectionChanged, this, &MainWindow::refresh);

  auto *shortcut = new QShortcut(QKeySequence(QKeySequence::Refresh), this);
  connect(shortcut, &QShortcut::activated, this, &MainWindow::refresh);

  auto *timer = new QTimer(this);
  connect(timer, &QTimer::timeout, this, &MainWindow::refresh);
  timer->start(kRefreshIntervalMilliseconds);
}

void MainWindow::connectSession() {
  connect(session_, &Session::stateChanged, sidePanel_, &SidePanel::setState);
  connect(session_, &Session::snapshotReady, this,
          [this](ChartPage page, const Snapshot &snapshot) {
            sidePanel_->showSummary(snapshot.summary);
            charts_->showBars(page, snapshot.bars);
            showConnected(true);
            showError({});
          });
  connect(session_, &Session::unavailable, this, [this](const QString &error) {
    showConnected(false);
    showError(error);
  });
  connect(session_, &Session::cleared, this, [this] {
    sidePanel_->clear();
    charts_->clear();
  });
  connect(session_, &Session::resetFailed, this, [this](const QString &error) {
    QMessageBox::warning(
        this, _("Clear all statistics"),
        QString(_("Failed to clear statistics: %1")).arg(error));
  });
}

void MainWindow::refresh() {
  session_->refresh(charts_->currentPage(), charts_->customRange());
}

void MainWindow::confirmReset() {
  if (!session_->canReset()) {
    return;
  }
  const auto choice = QMessageBox::question(
      this, _("Clear all statistics"),
      _("This permanently deletes all recorded input statistics. "
        "Continue?"));
  if (choice == QMessageBox::Yes) {
    session_->reset();
  }
}

void MainWindow::showConnected(bool connected) {
  const auto color =
      connected ? QStringLiteral("#2e7d32") : QStringLiteral("#c62828");
  const QString text = connected ? _("Connected") : _("Data unavailable");
  connectionLabel_->setText(
      QStringLiteral("<span style=\"color:%1\">●</span> %2")
          .arg(color, text.toHtmlEscaped()));
}

void MainWindow::showError(const QString &error) {
  const auto message =
      error.isEmpty() ? QString()
                      : QString(_("Failed to read statistics: %1")).arg(error);
  statusBar()->showMessage(message);
  // The status bar cuts off long messages, so keep the full text reachable.
  statusBar()->setToolTip(message.toHtmlEscaped());
}

}
