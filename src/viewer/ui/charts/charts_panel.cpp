// SPDX-License-Identifier: MIT

#include "viewer/ui/charts/charts_panel.h"

#include <utility>

#include <QHBoxLayout>
#include <QPushButton>
#include <QStackedWidget>
#include <QTabBar>
#include <QVBoxLayout>

#include <fcitx-utils/i18n.h>

#include "viewer/ui/charts/bar_chart_widget.h"
#include "viewer/ui/dialogs/custom_range_dialog.h"

namespace inputcounter {

ChartsPanel::ChartsPanel(QWidget *parent)
    : QWidget(parent), tabs_(new QTabBar(this)),
      customButton_(new QPushButton(_("Custom"), this)),
      stack_(new QStackedWidget(this)) {
  tabs_->setDocumentMode(true);
  tabs_->setDrawBase(false);
  tabs_->setExpanding(false);
  for (const char *title :
       {_("Last 24 hours"), _("Last 7 days"), _("Last 30 days"),
        _("Last 12 months"), _("All time")}) {
    tabs_->addTab(title);
  }
  customButton_->setFlat(true);
  customButton_->setCheckable(true);

  for (int page = 0; page <= static_cast<int>(ChartPage::Custom); ++page) {
    stack_->addWidget(new BarChartWidget(stack_));
  }

  auto *header = new QHBoxLayout;
  header->setContentsMargins(0, 0, 0, 0);
  header->addWidget(tabs_);
  header->addStretch(1);
  header->addWidget(customButton_);

  auto *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);
  layout->addLayout(header);
  layout->addWidget(stack_, 1);

  connect(tabs_, &QTabBar::currentChanged, this, &ChartsPanel::selectTab);
  connect(tabs_, &QTabBar::tabBarClicked, this, &ChartsPanel::selectTab);
  connect(customButton_, &QPushButton::clicked, this,
          &ChartsPanel::editCustomRange);
}

ChartPage ChartsPanel::currentPage() const {
  return static_cast<ChartPage>(stack_->currentIndex());
}

void ChartsPanel::showBars(ChartPage page, const ChartBars &bars) {
  chartAt(static_cast<int>(page))->setData(bars);
}

void ChartsPanel::clear() {
  for (int index = 0; index < stack_->count(); ++index) {
    chartAt(index)->setData({});
  }
}

void ChartsPanel::selectTab(int index) {
  const auto page = static_cast<ChartPage>(index);
  if (index < 0 || page == currentPage()) {
    return;
  }
  showPage(page);
  emit selectionChanged();
}

void ChartsPanel::editCustomRange() {
  auto selected =
      chooseCustomRange(*this, customRange_ ? &*customRange_ : nullptr);
  if (!selected) {
    customButton_->setChecked(currentPage() == ChartPage::Custom);
    return;
  }
  customRange_ = std::move(selected);
  showPage(ChartPage::Custom);
  emit selectionChanged();
}

void ChartsPanel::showPage(ChartPage page) {
  const bool custom = page == ChartPage::Custom;
  stack_->setCurrentIndex(static_cast<int>(page));
  if (!custom) {
    tabs_->setCurrentIndex(static_cast<int>(page));
  }
  customButton_->setChecked(custom);
}

BarChartWidget *ChartsPanel::chartAt(int index) const {
  return static_cast<BarChartWidget *>(stack_->widget(index));
}

}
