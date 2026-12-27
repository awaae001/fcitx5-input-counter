// SPDX-License-Identifier: MIT

#include "viewer/data/session.h"

#include <utility>

#include <QDateTime>

#include <fcitx-utils/i18n.h>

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
  load(selection_);
}

void Session::load(Selection selection) {
  const auto now = QDateTime::currentSecsSinceEpoch();
  client_.getSummary(
      summaryQuery(now),
      [this, now, selection = std::move(selection)](SummaryResult result) {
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
        auto query = chartQuery(
            selection.page, summary,
            selection.customRange ? &*selection.customRange : nullptr, now);
        if (query.ranges.empty()) {
          emit snapshotReady(selection.page, {summary, {}});
          finish(true);
          return;
        }
        client_.getBucketCounts(
            query.ranges,
            [this, page = selection.page, summary,
             bars = std::move(query.bars)](BucketResult result) mutable {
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
              if (std::size_t(counts.size()) != bars.size()) {
                emit unavailable(QString(_("Invalid statistics reply")));
                finish(false);
                return;
              }
              for (std::size_t i = 0; i < bars.size(); ++i) {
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
    load(selection_);
    return;
  }
  busy_ = false;
  emit stateChanged(busy_, available_);
}

}
