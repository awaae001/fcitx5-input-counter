// SPDX-License-Identifier: MIT

#ifndef FCITX5_INPUT_COUNTER_IC_TEXT_H
#define FCITX5_INPUT_COUNTER_IC_TEXT_H

#include <cstddef>
#include <string>
#include <string_view>

#include <fcitx-utils/key.h>
#include <fcitx-utils/misc.h>

#include <unicode/ubrk.h>

namespace inputcounter {

std::string textFromKey(const fcitx::Key &key);

class TextCounter final {
public:
  TextCounter();

  std::size_t count(std::string_view text, bool &inWord);

private:
  fcitx::UniqueCPtr<UBreakIterator, ubrk_close> iterator_;
};

}

#endif
