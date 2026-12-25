// SPDX-License-Identifier: MIT

#include "viewer/games_dialog.h"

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
  // Otherwise pressing Enter in the list would remove a game.
  removeButton_.setAutoDefault(false);

  auto *layout = new QVBoxLayout(this);
  layout->addWidget(hint);
  layout->addWidget(&list_, 1);
  layout->addWidget(buttons);

  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  connect(&removeButton_, &QPushButton::clicked, this,
          &GamesDialog::removeSelected);
  connect(&list_, &QTreeWidget::itemSelectionChanged, this, [this] {
    removeButton_.setEnabled(!list_.selectedItems().isEmpty());
  });
  connect(&list_, &QTreeWidget::itemChanged, this,
          [this](QTreeWidgetItem *item) {
            client_.setGame(item->text(kIdColumn),
                            item->checkState(kNameColumn) == Qt::Checked,
                            [dialog = QPointer(this)](ActionResult result) {
                              if (dialog) {
                                dialog->finishChange(result);
                              }
                            });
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
    dialog->showGames(std::get<GameRecords>(result));
  });
}

void GamesDialog::removeSelected() {
  for (const auto *item : list_.selectedItems()) {
    client_.removeGame(item->text(kIdColumn),
                       [dialog = QPointer(this)](ActionResult result) {
                         if (dialog) {
                           dialog->finishChange(result);
                         }
                       });
  }
}

void GamesDialog::finishChange(const ActionResult &result) {
  if (const auto *error = std::get_if<QString>(&result)) {
    showError(*error);
  }
  // Reload after failures too, so the list shows what is really stored.
  reload();
}

void GamesDialog::showGames(const GameRecords &games) {
  const QSignalBlocker blocker(&list_);
  const auto selected = list_.selectedItems();
  const auto selectedId =
      selected.isEmpty() ? QString() : selected.front()->text(kIdColumn);
  list_.clear();
  for (const auto &[id, game] : games) {
    const auto appId = QString::fromStdString(id);
    auto *item = new QTreeWidgetItem(&list_);
    item->setText(kNameColumn, game.name.empty()
                                   ? QStringLiteral("Steam App ") + appId
                                   : QString::fromStdString(game.name));
    item->setText(kIdColumn, appId);
    item->setCheckState(kNameColumn, game.isGame ? Qt::Checked : Qt::Unchecked);
    if (appId == selectedId) {
      list_.setCurrentItem(item);
    }
  }
  removeButton_.setEnabled(!list_.selectedItems().isEmpty());
}

void GamesDialog::showError(const QString &error) {
  QMessageBox::warning(this, _("Games"),
                       QString(_("Failed to access games: %1")).arg(error));
}

}
