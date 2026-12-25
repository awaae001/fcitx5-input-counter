// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_SIDE_PANEL_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_SIDE_PANEL_H

#include <QString>
#include <QWidget>

#include "common/statistics_types.h"

class QLabel;
class QPushButton;
class QVBoxLayout;

namespace inputcounter {

class SidePanel final : public QWidget {
  Q_OBJECT

public:
  explicit SidePanel(QWidget *parent = nullptr);

  void showSummary(const StatisticsSummary &summary);
  void showUnavailable(const QString &error);
  void setState(bool busy, bool available);
  void clear();

signals:
  void refreshRequested();
  void gamesRequested();
  void resetRequested();

private:
  QWidget *createOverview();
  QLabel *addValue(QVBoxLayout &layout, const QString &caption);

  QLabel *total_;
  QLabel *today_;
  QLabel *last24Hours_;
  QLabel *last7Days_;
  QLabel *unavailableLabel_;
  QPushButton *refreshButton_;
  QPushButton *clearButton_;
};

}

#endif
