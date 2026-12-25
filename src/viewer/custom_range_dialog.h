// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_CUSTOM_RANGE_DIALOG_H
#define FCITX5_INPUT_COUNTER_VIEWER_CUSTOM_RANGE_DIALOG_H

#include <optional>

#include "viewer/chart_range.h"

class QWidget;

namespace inputcounter {

std::optional<ChartRange> chooseCustomRange(QWidget &parent,
                                            const ChartRange *current);

}

#endif
