// SPDX-License-Identifier: MIT

#include "viewer/data/session.h"

#include <utility>
#include <fcitx-utils/i18n.h>
#include <QDateTime>

namespace inputcounter {

Session::Session(QObject *parent) : QObject(parent) {}

void Session::refresh(ChartPage page,
                      const std::optional<ChartRange> &customRange) {
  selection_ = {page, page == ChartPage::Custom ? customRange : std::nullopt};
  if (busy_) {
    refreshQueued_ = true;
    return;
  }
  busy_ = true;
  emit stateChanged(busy_, available_);
  load();
}

void Session::load() {
  const auto now = QDateTime::currentSecsSinceEpoch();
  client_.getSummary(summaryQuery(now), [this, now](SummaryResult result) {
    if (refreshQueued_) {
      finish(available_);
      return;
    }
    if (const auto *error = std::get_if<QString>(&result)) {
      emit unavailable(*error);
      finish(false);
      return;
    }

    const auto summary = std::get<StatisticsSummary>(result);
    const auto &[page, range] = selection_;
    auto query = chartQuery(page, summary, range ? &*range : nullptr, now);
    if (query.ranges.empty()) {
      emit snapshotReady(page, {summary, {}});
      finish(true);
      return;
    }
    client_.getBucketCounts(
        query.ranges, [this, page, summary, bars = std::move(query.bars)](
                          BucketResult result) mutable {
          if (refreshQueued_) {
            finish(available_);
            return;
          }
          if (const auto *error = std::get_if<QString>(&result)) {
            emit unavailable(*error);
            finish(false);
            return;
          }
          const auto &counts = std::get<QList<InputCounts>>(result);
          if (counts.size() != bars.size()) {
            emit unavailable(QString(_("Invalid statistics reply")));
            finish(false);
            return;
          }
          for (qsizetype i = 0; i < bars.size(); ++i) {
            bars[i].counts = counts[i];
          }
          emit snapshotReady(page, {summary, std::move(bars)});
          finish(true);
        });
  });
}

void Session::reset() {
  if (!canReset()) {
    return;
  }
  busy_ = true;
  emit stateChanged(busy_, available_);
  client_.reset([this](ActionResult result) {
    if (const auto *error = std::get_if<QString>(&result)) {
      emit unavailable({});
      emit resetFailed(*error);
      finish(false);
      return;
    }
    emit cleared();
    refreshQueued_ = true;
    finish(available_);
  });
}

void Session::finish(bool available) {
  available_ = available;
  if (std::exchange(refreshQueued_, false)) {
    load();
    return;
  }
  busy_ = false;
  emit stateChanged(busy_, available_);
}

}
