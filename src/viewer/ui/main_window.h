// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_MAIN_WINDOW_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_MAIN_WINDOW_H

#include <QMainWindow>

class QLabel;

namespace inputcounter {

class ChartsPanel;
class Session;
class SidePanel;

class MainWindow final : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);

private:
  void buildLayout();
  void connectActions();
  void connectSession();

  void refresh();
  void confirmReset();
  void showConnected(bool connected);
  void showError(const QString &error);

  Session *session_;
  SidePanel *sidePanel_;
  ChartsPanel *charts_;
  QLabel *connectionLabel_;
};

}

#endif
