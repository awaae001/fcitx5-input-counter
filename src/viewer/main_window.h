// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_H
#define FCITX5_INPUT_COUNTER_VIEWER_MAIN_WINDOW_H

#include <QMainWindow>
#include <QString>
#include <memory>

namespace inputcounter {

class ChartRange;
struct MainWindowUi;
class StatisticsClient;

class MainWindow final : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow() override;

private:
  void refresh();
  void showTab(int index);
  void editCustomRange();
  void confirmReset();
  void setBusy(bool busy);
  void setUnavailable(const QString &error = {});
  void finishOperation();
  void clearDisplay();

  std::unique_ptr<StatisticsClient> client_;
  std::unique_ptr<MainWindowUi> ui_;
  std::unique_ptr<ChartRange> customRange_;
  bool operationPending_ = false;
  bool refreshQueued_ = false;
  bool available_ = false;
  bool hasSnapshot_ = false;
};

}

#endif
