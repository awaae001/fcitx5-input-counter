// SPDX-License-Identifier: MIT

#include "core/text_counter.h"

#include <cstdint>
#include <stdexcept>

#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/utext.h>
#include <unicode/utypes.h>

namespace inputcounter {

TextCounter::TextCounter() {
  UErrorCode status = U_ZERO_ERROR;
  iterator_.reset(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status));
  if (U_FAILURE(status)) {
    throw std::runtime_error(u_errorName(status));
  }
}

bool TextCounter::isPrintableKey(const fcitx::Key &key) {
  constexpr fcitx::KeyStates shortcutStates{
      fcitx::KeyState::Ctrl,   fcitx::KeyState::Alt,   fcitx::KeyState::Super,
      fcitx::KeyState::Super2, fcitx::KeyState::Hyper, fcitx::KeyState::Hyper2,
      fcitx::KeyState::Meta};
  return !key.isModifier() && !key.states().testAny(shortcutStates) &&
         u_charType(fcitx::Key::keySymToUnicode(key.sym())) != U_CONTROL_CHAR;
}

std::size_t TextCounter::count(std::string_view text) {
  UErrorCode status = U_ZERO_ERROR;
  UText utf8Text = UTEXT_INITIALIZER;
  const fcitx::UniqueCPtr<UText, utext_close> closeText(&utf8Text);
  utext_openUTF8(&utf8Text, text.data(), static_cast<std::int64_t>(text.size()),
                 &status);
  ubrk_setUText(iterator_.get(), &utf8Text, &status);

  std::size_t result = 0;
  ubrk_first(iterator_.get());
  while (ubrk_next(iterator_.get()) != UBRK_DONE) {
    ++result;
  }
  return result;
}

}
