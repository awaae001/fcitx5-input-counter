// SPDX-License-Identifier: MIT

//! Defines which raw keys are text and how committed text is measured.

#include "core/text_counter.h"

#include <cstdint>
#include <optional>
#include <stdexcept>
#include <string>

#include <fcitx-utils/keysym.h>

#include <unicode/ubrk.h>
#include <unicode/utext.h>
#include <unicode/utypes.h>

namespace inputcounter {

namespace {

constexpr bool isUnicodeControl(std::uint32_t codePoint) {
  return codePoint <= 0x1f || (codePoint >= 0x7f && codePoint <= 0x9f);
}

/// Counts graphemes in pure ASCII text, or returns nullopt for other text.
///
/// CR LF is the only ASCII sequence that forms a multi-character cluster.
std::optional<std::size_t> countAscii(std::string_view text) {
  std::size_t result = 0;
  char previous = '\0';
  for (const char character : text) {
    if (static_cast<unsigned char>(character) >= 0x80) {
      return std::nullopt;
    }
    if (previous != '\r' || character != '\n') {
      ++result;
    }
    previous = character;
  }
  return result;
}

} // namespace

TextCounter::TextCounter() {
  UErrorCode status = U_ZERO_ERROR;
  iterator_.reset(ubrk_open(UBRK_CHARACTER, "root", nullptr, 0, &status));
  if (U_FAILURE(status)) {
    throw std::runtime_error(u_errorName(status));
  }
}

std::optional<std::string> TextCounter::textForKey(const fcitx::Key &key) {
  constexpr fcitx::KeyStates shortcutStates{
      fcitx::KeyState::Ctrl,   fcitx::KeyState::Alt,   fcitx::KeyState::Super,
      fcitx::KeyState::Super2, fcitx::KeyState::Hyper, fcitx::KeyState::Hyper2,
      fcitx::KeyState::Meta};
  if (key.isModifier() || key.states().testAny(shortcutStates)) {
    return std::nullopt;
  }

  const auto codePoint = fcitx::Key::keySymToUnicode(key.sym());
  if (isUnicodeControl(codePoint)) {
    return std::nullopt;
  }

  auto text = fcitx::Key::keySymToUTF8(key.sym());
  if (text.empty()) {
    return std::nullopt;
  }
  return text;
}

std::size_t TextCounter::count(std::string_view text) {
  // Most direct key input is ASCII and does not need ICU.
  if (const auto ascii = countAscii(text)) {
    return *ascii;
  }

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

  static constexpr UChar kEmptyText = 0;
  status = U_ZERO_ERROR;
  ubrk_setText(iterator_.get(), &kEmptyText, 0, &status);
  return result;
}

} // namespace inputcounter
