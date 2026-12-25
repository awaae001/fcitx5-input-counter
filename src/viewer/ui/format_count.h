// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_VIEWER_UI_FORMAT_COUNT_H
#define FCITX5_INPUT_COUNTER_VIEWER_UI_FORMAT_COUNT_H

#include <cstdint>

#include <QLocale>
#include <QString>

namespace inputcounter {

inline QString formatCount(std::uint64_t value) {
  return QLocale().toString(static_cast<qulonglong>(value));
}

inline QString format(std::uint64_t value) { return formatCount(value); }

}

#endif
