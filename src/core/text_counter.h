// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_TEXT_COUNTER_H
#define FCITX5_INPUT_COUNTER_TEXT_COUNTER_H

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

#include <fcitx-utils/key.h>
#include <fcitx-utils/misc.h>

#include <unicode/ubrk.h>

namespace inputcounter {

class TextCounter final {
public:
  TextCounter();

  TextCounter(const TextCounter &) = delete;
  TextCounter &operator=(const TextCounter &) = delete;

  static std::optional<std::string> textForKey(const fcitx::Key &key);

  std::size_t count(std::string_view text);

private:
  fcitx::UniqueCPtr<UBreakIterator, ubrk_close> iterator_;
};

}

#endif
