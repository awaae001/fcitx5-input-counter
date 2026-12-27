// SPDX-License-Identifier: MIT

#include "viewer/ui/charts/bar_chart_widget.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QToolTip>

#include <fcitx-utils/i18n.h>

#include "viewer/ui/format_count.h"

namespace inputcounter {
namespace {
constexpr int kGridLines = 4;
constexpr int kTopMargin = 10;
constexpr int kBottomMargin = 26;
constexpr int kRightMargin = 8;
constexpr int kLabelGap = 6;
constexpr QColor kKeysColor(0xf0, 0xa0, 0x30);

std::uint64_t tallest(const ChartBar &bar) {
  return std::max(bar.counts.chars, bar.counts.keys);
}

double axisMaximum(double value) {
  const double magnitude = std::pow(10.0, std::floor(std::log10(value)));
  for (const double fraction : {1.0, 2.0, 2.5, 5.0}) {
    if (value / magnitude <= fraction) {
      return fraction * magnitude;
    }
  }
  return 10.0 * magnitude;
}

double barHeight(double value, double axisMax, double plotHeight) {
  return value > 0.0 ? std::max(2.0, value / axisMax * plotHeight) : 0.0;
}

void paintGrid(QPainter &painter, const QRectF &plot, int leftMargin,
               double axisMax, const QFontMetrics &metrics,
               const QPalette &palette) {
  for (int index = 0; index <= kGridLines; ++index) {
    const double ratio = static_cast<double>(index) / kGridLines;
    const double y = plot.bottom() - ratio * plot.height();

    painter.setPen(palette.color(QPalette::Mid));
    painter.drawLine(QPointF(plot.left(), y), QPointF(plot.right(), y));

    painter.setPen(palette.color(QPalette::Text));
    painter.drawText(QRectF(0, y - metrics.height() / 2.0,
                            leftMargin - kLabelGap, metrics.height()),
                     Qt::AlignRight | Qt::AlignVCenter,
                     formatCount(static_cast<std::uint64_t>(ratio * axisMax)));
  }
}

void paintBar(QPainter &painter, const QRectF &plot, double center,
              double width, std::uint64_t count, double axisMax,
              const QColor &color) {
  const double height =
      barHeight(static_cast<double>(count), axisMax, plot.height());
  const QRectF bar(center - width / 2.0, plot.bottom() - height, width, height);
  if (height > 8.0) {
    QPainterPath path;
    path.addRoundedRect(bar, 3.0, 3.0);
    painter.fillPath(path, color);
  } else {
    painter.fillRect(bar, color);
  }
}

void paintBars(QPainter &painter, const ChartBars &data, const QRectF &plot,
               double axisMax, double slotWidth, int hoverIndex,
               const QPalette &palette) {
  const auto count = static_cast<int>(data.size());
  const double charsWidth = std::max(2.0, slotWidth * 0.65);
  const double keysWidth = std::max(3.0, slotWidth * 0.85);
  const int maxLabels = std::max(1, static_cast<int>(plot.width()) / 36);
  const int labelEvery = std::max(1, (count + maxLabels - 1) / maxLabels);
  const QColor charsColor = palette.color(QPalette::Highlight);

  for (int index = 0; index < count; ++index) {
    const auto &counts = data[index].counts;
    const double center = plot.left() + (index + 0.5) * slotWidth;
    const int lightness = index == hoverIndex ? 125 : 100;
    paintBar(painter, plot, center, keysWidth, counts.keys, axisMax,
             kKeysColor.lighter(lightness));
    paintBar(painter, plot, center, charsWidth, counts.chars, axisMax,
             charsColor.lighter(lightness));

    if (index % labelEvery == 0) {
      const double labelWidth = slotWidth * labelEvery;
      const QRectF label(plot.left() + index * slotWidth -
                             (labelWidth - slotWidth) / 2.0,
                         plot.bottom() + 4.0, labelWidth, kBottomMargin - 6.0);
      painter.setPen(palette.color(QPalette::Text));
      painter.drawText(label, Qt::AlignHCenter | Qt::AlignTop,
                       data[index].label);
    }
  }
}

void paintHover(QPainter &painter, const ChartBars &data, const QRectF &plot,
                double axisMax, double slotWidth, int hoverIndex,
                const QFontMetrics &metrics, const QPalette &palette) {
  if (hoverIndex < 0 || hoverIndex >= static_cast<int>(data.size())) {
    return;
  }

  const auto &counts = data[hoverIndex].counts;
  const double value = static_cast<double>(tallest(data[hoverIndex]));
  const QString text = QStringLiteral("%1 / %2").arg(formatCount(counts.chars),
                                                     formatCount(counts.keys));
  const double slotX = plot.left() + hoverIndex * slotWidth;
  const double barTop =
      plot.bottom() - barHeight(value, axisMax, plot.height());

  QFont font = painter.font();
  font.setBold(true);
  painter.setFont(font);
  const int textWidth = painter.fontMetrics().horizontalAdvance(text) + 4;
  const double maximumTextX = std::max(plot.left(), plot.right() - textWidth);
  const double textX = std::clamp(slotX + (slotWidth - textWidth) / 2.0,
                                  plot.left(), maximumTextX);
  const double textY = std::max(plot.top(), barTop - metrics.height() - 2.0);

  painter.setPen(palette.color(QPalette::Text));
  painter.drawText(QRectF(textX, textY, textWidth, metrics.height()),
                   Qt::AlignHCenter | Qt::AlignVCenter, text);
}

}

BarChartWidget::BarChartWidget(QWidget *parent) : QWidget(parent) {
  setMouseTracking(true);
}

void BarChartWidget::setData(ChartBars data) {
  data_ = std::move(data);
  update();
}

void BarChartWidget::paintEvent(QPaintEvent *) {
  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.fillRect(rect(), palette().color(QPalette::Base));

  const auto maximumEntry = std::max_element(
      data_.begin(), data_.end(), [](const auto &left, const auto &right) {
        return tallest(left) < tallest(right);
      });
  const auto maximum = maximumEntry == data_.end() ? 0 : tallest(*maximumEntry);
  if (data_.empty() || maximum == 0) {
    plotRect_ = {};
    slotWidth_ = 0.0;
    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(rect(), Qt::AlignCenter, _("No data recorded yet"));
    return;
  }

  const double axisMax = axisMaximum(static_cast<double>(maximum));
  const QFontMetrics metrics = painter.fontMetrics();
  const int leftMargin = metrics.horizontalAdvance(
                             formatCount(static_cast<std::uint64_t>(axisMax))) +
                         2 * kLabelGap;
  plotRect_ =
      QRectF(leftMargin, kTopMargin, width() - leftMargin - kRightMargin,
             height() - kTopMargin - kBottomMargin);
  if (plotRect_.width() <= 0.0 || plotRect_.height() <= 0.0) {
    plotRect_ = {};
    slotWidth_ = 0.0;
    return;
  }

  slotWidth_ = plotRect_.width() / static_cast<int>(data_.size());
  paintGrid(painter, plotRect_, leftMargin, axisMax, metrics, palette());
  painter.setPen(QPen(palette().color(QPalette::Dark), 1));
  painter.drawLine(QPointF(plotRect_.left(), plotRect_.bottom()),
                   QPointF(plotRect_.right(), plotRect_.bottom()));
  painter.drawLine(QPointF(plotRect_.left(), plotRect_.top()),
                   QPointF(plotRect_.left(), plotRect_.bottom()));
  paintBars(painter, data_, plotRect_, axisMax, slotWidth_, hoverIndex_,
            palette());
  paintHover(painter, data_, plotRect_, axisMax, slotWidth_, hoverIndex_,
             metrics, palette());
}

void BarChartWidget::mouseMoveEvent(QMouseEvent *event) {
  int index = -1;
  if (!data_.empty() && slotWidth_ > 0.0 &&
      plotRect_.contains(event->position())) {
    index = static_cast<int>((event->position().x() - plotRect_.left()) /
                             slotWidth_);
    index = std::clamp(index, 0, static_cast<int>(data_.size()) - 1);
  }

  if (index != hoverIndex_) {
    hoverIndex_ = index;
    update();
  }

  if (index >= 0) {
    QToolTip::showText(event->globalPosition().toPoint(),
                       QString(_("%1\nCharacters: %2\nKey presses: %3"))
                           .arg(data_[index].label,
                                formatCount(data_[index].counts.chars),
                                formatCount(data_[index].counts.keys)),
                       this);
  } else {
    QToolTip::hideText();
  }
  QWidget::mouseMoveEvent(event);
}

void BarChartWidget::leaveEvent(QEvent *event) {
  if (hoverIndex_ != -1) {
    hoverIndex_ = -1;
    update();
  }
  QToolTip::hideText();
  QWidget::leaveEvent(event);
}

}
