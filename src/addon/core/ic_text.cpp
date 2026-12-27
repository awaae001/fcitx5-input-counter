// SPDX-License-Identifier: MIT

#include "addon/core/ic_text.h"

#include <cstdint>
#include <stdexcept>

#include <fcitx-utils/keysym.h>

#include <unicode/ubrk.h>
#include <unicode/uchar.h>
#include <unicode/uscript.h>
#include <unicode/utext.h>
#include <unicode/utypes.h>

namespace inputcounter {

std::string textFromKey(const fcitx::Key &key) {
  constexpr fcitx::KeyStates shortcutStates{
      fcitx::KeyState::Ctrl,   fcitx::KeyState::Alt,   fcitx::KeyState::Super,
      fcitx::KeyState::Super2, fcitx::KeyState::Hyper, fcitx::KeyState::Hyper2,
      fcitx::KeyState::Meta};
  if (key.states().testAny(shortcutStates) || key.sym() == FcitxKey_BackSpace) {
    return {};
  }
  return fcitx::Key::keySymToUTF8(key.sym());
}

TextCounter::TextCounter() {
  UErrorCode status = U_ZERO_ERROR;
  iterator_.reset(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status));
  if (U_FAILURE(status)) {
    throw std::runtime_error(u_errorName(status));
  }
}

std::size_t TextCounter::count(std::string_view text, bool &inWord) {
  if (text.empty()) {
    return 0;
  }
  const auto countCharacter = [&inWord](UChar32 character) {
    const bool isWord =
        u_isdigit(character) ||
        u_getIntPropertyValue(character, UCHAR_SCRIPT) == USCRIPT_LATIN;
    const bool counted = isWord ? !inWord : character >= 0x80;
    inWord = isWord || (inWord && character == '\'');
    return counted;
  };
  if (text.size() == 1 && static_cast<unsigned char>(text.front()) < 0x80) {
    return countCharacter(text.front());
  }

  UErrorCode status = U_ZERO_ERROR;
  UText utf8Text = UTEXT_INITIALIZER;
  const fcitx::UniqueCPtr<UText, utext_close> closeText(&utf8Text);
  utext_openUTF8(&utf8Text, text.data(), static_cast<std::int64_t>(text.size()),
                 &status);
  ubrk_setUText(iterator_.get(), &utf8Text, &status);

  std::size_t result = 0;
  auto start = ubrk_first(iterator_.get());
  for (auto end = ubrk_next(iterator_.get()); end != UBRK_DONE;
       end = ubrk_next(iterator_.get())) {
    result += countCharacter(utext_char32At(&utf8Text, start));
    start = end;
  }
  return result;
}

}
