// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_DIALOGS_GAMES_DIALOG_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_DIALOGS_GAMES_DIALOG_H

#include <QDialog>

#include "viewer/data/statistics_client.h"

class QPushButton;
class QTreeWidget;

namespace inputcounter {

class GamesDialog final : public QDialog {
  Q_OBJECT

public:
  GamesDialog(StatisticsClient &client, QWidget *parent);

private:
  void reload();
  void removeSelected();
  void finishChange(const ActionResult &result);
  void showGames(const GameRecords &games);
  void showError(const QString &error);

  StatisticsClient &client_;
  QTreeWidget &list_;
  QPushButton &removeButton_;
};

}

#endif
