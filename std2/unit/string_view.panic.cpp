// The panics of std2::basic_string_view: text that isn't well-formed UTF at
// construction, substr past the end or through a character, and split with
// an empty separator.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t utf8 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t utf8-cut 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t utf16 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t utf32 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t wide 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t range 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t range-empty 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t split-start 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t split-end 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t split-default 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t split-pair 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t separator 2>&1 | FileCheck %s --check-prefix=SEPARATOR
// RUN: not --crash %t separator-wide 2>&1 | FileCheck %s --check-prefix=SEPARATOR
// UTF: invalid utf detected
// RANGE: substr position is out of range
// SPLIT: substr splits a character
// SEPARATOR: split with an empty separator

#include <cstring>

#include "Inputs/check.h"

#feature on safety

bool is(const char* mode, const char* want) { return std::strcmp(mode, want) == 0; }

// A stray continuation byte.
void utf8() safe {
  std2::vector<char> v{};
  mut v.push_back('a');
  mut v.push_back(static_cast<char>(0x80));
  std2::string_view s(v.slice());
}

// A three-byte character missing its last byte.
void utf8_cut() safe {
  std2::vector<char> v{};
  mut v.push_back(static_cast<char>(0xe2));
  mut v.push_back(static_cast<char>(0x82));
  std2::string_view s(v.slice());
}

// A low surrogate with no high surrogate before it.
void utf16() safe {
  std2::vector<char16_t> v{};
  mut v.push_back(char16_t(0xdc00));
  std2::u16string_view s(v.slice());
}

void utf32() safe {
  std2::vector<char32_t> v{};
  mut v.push_back(char32_t(0x110000));
  std2::u32string_view s(v.slice());
}

void wide() safe {
  std2::vector<wchar_t> v{};
  mut v.push_back(wchar_t(0xd800));
  std2::wstring_view s(v.slice());
}

void range() safe {
  std2::string_view v = "abc";
  v.substr(4);
}

void range_empty() safe {
  std2::string_view v = "";
  v.substr(1, 0);
}

// "é" is two bytes, at positions 1 and 2.
void split_start() safe {
  std2::string_view v = "aéb";
  v.substr(2, 2);
}

void split_end() safe {
  std2::string_view v = "aéb";
  v.substr(0, 2);
}

// The default length runs to the end, so only the start can split.
void split_default() safe {
  std2::string_view v = "a€";
  v.substr(3);
}

// Between the two units of a surrogate pair.
void split_pair() safe {
  std2::u16string_view v = u"a\U0001f600";
  v.substr(0, 2);
}

void separator() safe {
  std2::string_view v = "a,b";
  v.split("");
}

void separator_wide() safe {
  std2::u32string_view v = U"a,b";
  v.split(U"");
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe {
    if (is(mode, "utf8")) utf8();
    if (is(mode, "utf8-cut")) utf8_cut();
    if (is(mode, "utf16")) utf16();
    if (is(mode, "utf32")) utf32();
    if (is(mode, "wide")) wide();
    if (is(mode, "range")) range();
    if (is(mode, "range-empty")) range_empty();
    if (is(mode, "split-start")) split_start();
    if (is(mode, "split-end")) split_end();
    if (is(mode, "split-default")) split_default();
    if (is(mode, "split-pair")) split_pair();
    if (is(mode, "separator")) separator();
    if (is(mode, "separator-wide")) separator_wide();
  }
  return 0;
}
