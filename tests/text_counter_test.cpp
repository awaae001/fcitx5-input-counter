// SPDX-License-Identifier: MIT

#include "core/text_counter.h"

#include <array>

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>

#include "test_support.h"

namespace {

using inputcounter::TextCounter;
using inputcounter::test::require;

void rejects_control_keys() {
  constexpr std::array controls{
      FcitxKey_BackSpace, FcitxKey_Tab,    FcitxKey_Linefeed, FcitxKey_Clear,
      FcitxKey_Return,    FcitxKey_Escape, FcitxKey_Delete,
  };

  for (const auto keySym : controls) {
    require(!TextCounter::isPrintableKey(fcitx::Key(keySym)),
            "control key was accepted as text");
  }
}

void accepts_printable_unicode() {
  const auto keySym = fcitx::Key::keySymFromUnicode(0x4e2d);
  require(TextCounter::isPrintableKey(fcitx::Key(keySym)),
          "printable Unicode key was not accepted");
  require(TextCounter::isPrintableKey(fcitx::Key(FcitxKey_space)),
          "space was not counted");
  require(TextCounter::isPrintableKey(
              fcitx::Key(FcitxKey_A, fcitx::KeyState::Shift)),
          "shifted letter was not counted");
}

void rejects_shortcut_chords() {
  require(!TextCounter::isPrintableKey(
              fcitx::Key(FcitxKey_a, fcitx::KeyState::Ctrl)),
          "shortcut chord was accepted as text");
}

void rejects_modifier_keys() {
  require(!TextCounter::isPrintableKey(fcitx::Key(FcitxKey_Shift_L)),
          "modifier key was accepted as text");
  require(!TextCounter::isPrintableKey(fcitx::Key(FcitxKey_F1)),
          "function key was accepted as text");
}

void counts_family_emoji_once() {
  TextCounter counter;

  const auto count = counter.count("👨‍👩‍👧‍👦");

  require(count == 1, "family emoji was split into code points");
}

void joins_combining_marks_to_their_base() {
  TextCounter counter;

  const auto count = counter.count("e\xcc\x81");

  require(count == 1, "combining mark was split from its base");
}

void counts_separate_graphemes_independently() {
  TextCounter counter;

  const auto count = counter.count("a👩‍💻中");

  require(count == 3, "separate graphemes were not counted independently");
}

void counts_ascii_like_unicode_text() {
  TextCounter counter;

  require(counter.count("") == 0, "empty text was counted");
  require(counter.count("a b\t") == 4, "ASCII characters were miscounted");
  require(counter.count("a\r\nb") == 3, "CR LF was split in ASCII text");
  require(counter.count("中\r\nb") == 3, "CR LF was split in Unicode text");
  require(counter.count("\n\r\r\n") == 3, "line breaks were miscounted");
}

}

int main() {
  counts_ascii_like_unicode_text();
  rejects_control_keys();
  accepts_printable_unicode();
  rejects_shortcut_chords();
  rejects_modifier_keys();
  counts_family_emoji_once();
  joins_combining_marks_to_their_base();
  counts_separate_graphemes_independently();
}
