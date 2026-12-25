// SPDX-License-Identifier: MIT

#include "viewer/ui/side_panel.h"

#include <algorithm>

#include <QHBoxLayout>
#include <QIcon>
#include <QKeySequence>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include <fcitx-utils/i18n.h>

#include "viewer/ui/format_count.h"

namespace inputcounter {

SidePanel::SidePanel(QWidget *parent) : QWidget(parent) {
  auto *overview = createOverview();

  unavailableLabel_ = new QLabel(this);
  unavailableLabel_->setForegroundRole(QPalette::PlaceholderText);
  unavailableLabel_->setTextFormat(Qt::PlainText);
  unavailableLabel_->setWordWrap(true);

  refreshButton_ = new QPushButton(
      style()->standardIcon(QStyle::SP_BrowserReload), _("Refresh"), this);
  refreshButton_->setToolTip(QKeySequence(QKeySequence::Refresh).toString());

  clearButton_ = new QPushButton(style()->standardIcon(QStyle::SP_TrashIcon),
                                 _("Clear all"), this);

  auto *gamesButton = new QPushButton(
      QIcon::fromTheme(QStringLiteral("applications-games")), {}, this);
  if (gamesButton->icon().isNull()) {
    gamesButton->setText(QStringLiteral("G"));
  }
  gamesButton->setToolTip(_("Games"));
  gamesButton->setAccessibleName(_("Games"));
  const auto side = clearButton_->sizeHint().height();
  gamesButton->setFixedSize(side, side);

  auto *bottomRow = new QHBoxLayout;
  bottomRow->setSpacing(6);
  bottomRow->addWidget(gamesButton);
  bottomRow->addWidget(clearButton_, 1);

  auto *layout = new QVBoxLayout(this);
  layout->setSpacing(10);
  layout->addWidget(overview);
  layout->addWidget(unavailableLabel_);
  layout->addStretch(1);
  layout->addWidget(refreshButton_);
  layout->addLayout(bottomRow);

  setMinimumWidth(2 * std::max({overview->sizeHint().width(),
                                refreshButton_->sizeHint().width(),
                                clearButton_->sizeHint().width()}));

  connect(refreshButton_, &QPushButton::clicked, this,
          &SidePanel::refreshRequested);
  connect(gamesButton, &QPushButton::clicked, this, &SidePanel::gamesRequested);
  connect(clearButton_, &QPushButton::clicked, this,
          &SidePanel::resetRequested);

  clear();
  showUnavailable({});
  setState(false, false);
}

void SidePanel::showSummary(const StatisticsSummary &summary) {
  total_->setText(formatCount(summary.total));
  today_->setText(formatCount(summary.today));
  last24Hours_->setText(formatCount(summary.last24Hours));
  last7Days_->setText(formatCount(summary.last7Days));
  unavailableLabel_->hide();
}

void SidePanel::showUnavailable(const QString &error) {
  unavailableLabel_->setText(
      error.isEmpty() ? QString(_("Data unavailable"))
                      : QString(_("Failed to read statistics: %1")).arg(error));
  unavailableLabel_->show();
}

void SidePanel::setState(bool busy, bool available) {
  refreshButton_->setEnabled(!busy);
  clearButton_->setEnabled(!busy && available);
}

void SidePanel::clear() {
  for (auto *value : {total_, today_, last24Hours_, last7Days_}) {
    value->setText(QStringLiteral("—"));
  }
}

QWidget *SidePanel::createOverview() {
  auto *overview = new QWidget(this);
  auto *layout = new QVBoxLayout(overview);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(2);
  total_ = addValue(*layout, _("Total"));
  today_ = addValue(*layout, _("Today"));
  last24Hours_ = addValue(*layout, _("Last 24 hours"));
  last7Days_ = addValue(*layout, _("Last 7 days"));
  return overview;
}

QLabel *SidePanel::addValue(QVBoxLayout &layout, const QString &caption) {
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
  return value;
}

}
