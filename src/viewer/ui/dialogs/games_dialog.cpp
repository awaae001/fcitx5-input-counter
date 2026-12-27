// SPDX-License-Identifier: MIT

#include "viewer/ui/dialogs/games_dialog.h"

#include <variant>

#include <QDialogButtonBox>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTreeWidget>
#include <QVBoxLayout>

#include <fcitx-utils/i18n.h>

namespace inputcounter {

namespace {

constexpr int kNameColumn = 0;
constexpr int kIdColumn = 1;

}

GamesDialog::GamesDialog(StatisticsClient &client, QWidget *parent)
    : QDialog(parent), client_(client), list_(*new QTreeWidget(this)),
      removeButton_(*new QPushButton(_("Forget"), this)) {
  setWindowTitle(_("Games"));
  resize(460, 320);

  auto *hint = new QLabel(
      _("Manage all your registered games here: remove / view"), this);
  hint->setWordWrap(true);

  list_.setHeaderLabels({_("Game"), _("AppID")});
  list_.setRootIsDecorated(false);
  list_.header()->setStretchLastSection(false);
  list_.header()->setSectionResizeMode(kNameColumn, QHeaderView::Stretch);

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
  buttons->addButton(&removeButton_, QDialogButtonBox::ActionRole);
  removeButton_.setEnabled(false);
  removeButton_.setAutoDefault(false);

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(hint);
  layout->addWidget(&list_, 1);
  layout->addWidget(buttons);

  const auto finishChange = [dialog = QPointer(this)](ActionResult result) {
    if (!dialog) {
      return;
    }
    if (const auto *error = std::get_if<QString>(&result)) {
      dialog->showError(*error);
    }
    dialog->reload();
  };

  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(&removeButton_, &QPushButton::clicked, this, [this, finishChange] {
    for (const auto *item : list_.selectedItems()) {
      client_.removeGame(item->text(kIdColumn), finishChange);
    }
  });
  connect(&list_, &QTreeWidget::itemSelectionChanged, this, [this] {
    removeButton_.setEnabled(!list_.selectedItems().isEmpty());
  });
  connect(&list_, &QTreeWidget::itemChanged, this,
          [this, finishChange](QTreeWidgetItem *item) {
            client_.setGame(item->text(kIdColumn),
                            item->checkState(kNameColumn) == Qt::Checked,
                            finishChange);
          });

  reload();
}

void GamesDialog::reload() {
  client_.getGames([dialog = QPointer(this)](GamesResult result) {
    if (!dialog) {
      return;
    }
    if (const auto *error = std::get_if<QString>(&result)) {
      dialog->showError(*error);
      return;
    }

    auto &list = dialog->list_;
    const QSignalBlocker blocker(&list);
    const auto selected = list.selectedItems();
    const auto selectedId =
        selected.isEmpty() ? QString() : selected.front()->text(kIdColumn);
    list.clear();
    for (const auto &[id, game] : std::get<GameRecords>(result)) {
      const auto appId = QString::fromStdString(id);
      auto *item = new QTreeWidgetItem(&list);
      item->setText(kNameColumn, game.name.empty()
                                     ? QStringLiteral("Steam App ") + appId
                                     : QString::fromStdString(game.name));
      item->setText(kIdColumn, appId);
      item->setCheckState(kNameColumn,
                          game.isGame ? Qt::Checked : Qt::Unchecked);
      if (appId == selectedId) {
        list.setCurrentItem(item);
      }
    }
    dialog->removeButton_.setEnabled(!list.selectedItems().isEmpty());
  });
}

void GamesDialog::showError(const QString &error) {
  QMessageBox::warning(this, _("Games"),
                       QString(_("Failed to access games: %1")).arg(error));
}

}
