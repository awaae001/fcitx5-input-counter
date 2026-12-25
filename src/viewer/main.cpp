// SPDX-License-Identifier: MIT

#include <QApplication>
#include <QIcon>
#include <QString>
#include <clocale>

#include <fcitx-utils/i18n.h>

#include "viewer/ui/main_window.h"

int main(int argc, char *argv[]) {
  std::setlocale(LC_ALL, "");
  fcitx::registerDomain(FCITX_GETTEXT_DOMAIN, INPUT_COUNTER_LOCALEDIR);

  QApplication app(argc, argv);
  QApplication::setApplicationName(
      QStringLiteral("fcitx5-input-counter-viewer"));
  QApplication::setApplicationDisplayName(QString(_("Input Counter")));
  QApplication::setDesktopFileName(
      QStringLiteral("fcitx5-input-counter-viewer"));

  inputcounter::MainWindow window;
  window.setWindowIcon(
      QIcon::fromTheme(QStringLiteral("fcitx5-input-counter")));
  window.show();
  return QApplication::exec();
}
