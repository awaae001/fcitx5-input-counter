// SPDX-License-Identifier: MIT

#include "addon/core/ic_text.h"

#include <cstddef>
#include <string_view>

#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>

#include "test_support.h"

namespace {

using fcitx::Key;
using inputcounter::TextCounter;
using inputcounter::textFromKey;
using inputcounter::test::require;

std::size_t countText(std::string_view text) {
  bool inWord = false;
  return TextCounter().count(text, inWord);
}

std::size_t typeKeys(TextCounter &counter, bool &inWord,
                     std::string_view ascii) {
  std::size_t result = 0;
  for (const char character : ascii) {
    result += counter.count(textFromKey(Key(Key::keySymFromUnicode(character))),
                            inWord);
  }
  return result;
}

void counts_english_by_word() {
  require(countText("") == 0, "empty text was counted");
  require(countText("hello world") == 2, "words were miscounted");
  require(countText("foo,bar") == 2, "punctuation did not split words");
  require(countText("don't") == 1, "apostrophe split a word");
  require(countText("fcitx5 2024") == 2, "digits were miscounted");
  require(countText("caf\xc3\xa9 e\xcc\x81t\xc3\xa9") == 2,
          "accented letters split a word");
  require(countText(" \t\r\n.,!") == 0, "separators were counted");
}

void counts_other_text_by_grapheme() {
  require(countText("你好，世界") == 5, "Chinese was miscounted");
  require(countText("用 fcitx5 打字") == 4, "mixed text was miscounted");
  require(countText("안녕") == 2, "Korean was miscounted");
  require(countText("👨‍👩‍👧‍👦") == 1,
          "family emoji was split");
  require(countText("a👩‍💻中") == 3, "graphemes were miscounted");
}

void counts_typed_words() {
  TextCounter counter;
  bool inWord = false;
  require(typeKeys(counter, inWord, "h") == 1, "first letter was not counted");
  require(typeKeys(counter, inWord, "ello") == 0, "word was counted twice");
  require(typeKeys(counter, inWord, " world") == 1,
          "second word was miscounted");
  require(counter.count(textFromKey(Key(FcitxKey_Return)), inWord) == 0,
          "Return was counted");
  require(typeKeys(counter, inWord, "foo") == 1, "Return did not end the word");
}

void ignores_keys_without_text() {
  TextCounter counter;
  bool inWord = false;
  typeKeys(counter, inWord, "foo");
  for (const auto &key :
       {Key(FcitxKey_BackSpace), Key(FcitxKey_Shift_L), Key(FcitxKey_Caps_Lock),
        Key(FcitxKey_ISO_Level3_Shift), Key(FcitxKey_F1), Key(FcitxKey_Left),
        Key(FcitxKey_a, fcitx::KeyState::Ctrl)}) {
    require(counter.count(textFromKey(key), inWord) == 0,
            "key without text was counted");
    require(typeKeys(counter, inWord, "o") == 0,
            "key without text ended the word");
  }
}

void joins_commits_and_keys() {
  TextCounter counter;
  bool inWord = false;
  require(counter.count("caf", inWord) == 1, "commit was miscounted");
  require(counter.count("é", inWord) == 0, "second commit started a new word");
  require(typeKeys(counter, inWord, "s") == 0, "key started a new word");
  require(counter.count("你好", inWord) == 2, "Chinese was miscounted");
  require(typeKeys(counter, inWord, "ok") == 1,
          "word after Chinese was miscounted");
}

void keeps_words_separate_between_inputs() {
  TextCounter counter;
  bool first = false;
  bool second = false;
  require(typeKeys(counter, first, "foo") == 1, "first input was miscounted");
  require(typeKeys(counter, second, "bar") == 1, "inputs shared a word");
  require(typeKeys(counter, first, "o") == 0, "first input lost its word");
}

}

int main() {
  counts_english_by_word();
  counts_other_text_by_grapheme();
  counts_typed_words();
  ignores_keys_without_text();
  joins_commits_and_keys();
  keeps_words_separate_between_inputs();
}
