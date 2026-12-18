// The panics of std2::basic_string: construction from text that isn't
// well-formed UTF, insert, erase, replace and substr at a position past the
// end or inside a character, push of a value that isn't a character, and a
// capacity too large to allocate.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t utf 2>&1 | FileCheck %s --check-prefix=UTF
// RUN: not --crash %t insert-range 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t insert-split 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t insert-empty 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t insert-pair 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t erase-range 2>&1 | FileCheck %s --check-prefix=ERASE-RANGE
// RUN: not --crash %t erase-start 2>&1 | FileCheck %s --check-prefix=ERASE-SPLIT
// RUN: not --crash %t erase-end 2>&1 | FileCheck %s --check-prefix=ERASE-SPLIT
// RUN: not --crash %t replace-range 2>&1 | FileCheck %s --check-prefix=ERASE-RANGE
// RUN: not --crash %t replace-split 2>&1 | FileCheck %s --check-prefix=ERASE-SPLIT
// RUN: not --crash %t substr-range 2>&1 | FileCheck %s --check-prefix=SUBSTR-RANGE
// RUN: not --crash %t substr-split 2>&1 | FileCheck %s --check-prefix=SUBSTR-SPLIT
// RUN: not --crash %t push-surrogate 2>&1 | FileCheck %s --check-prefix=PUSH
// RUN: not --crash %t push-low-surrogate 2>&1 | FileCheck %s --check-prefix=PUSH
// RUN: not --crash %t push-large 2>&1 | FileCheck %s --check-prefix=PUSH
// RUN: not --crash %t capacity 2>&1 | FileCheck %s --check-prefix=CAPACITY
// RUN: not --crash %t no-memory 2>&1 | FileCheck %s --check-prefix=NOMEM
// UTF: invalid utf detected
// INSERT: string insert position is out of range or splits a character
// ERASE-RANGE: string erase position is out of range
// ERASE-SPLIT: string erase splits a character
// SUBSTR-RANGE: substr position is out of range
// SUBSTR-SPLIT: substr splits a character
// PUSH: push of a value that is not a Unicode scalar value
// CAPACITY: capacity overflow
// NOMEM: memory allocation failed

#include <cstring>

#include "Inputs/check.h"

#feature on safety

bool is(const char* mode, const char* want) { return std::strcmp(mode, want) == 0; }

void utf() safe {
  std2::vector<char> v{};
  mut v.push_back(static_cast<char>(0xff));
  std2::string s(v.slice());
}

void insert_range() safe {
  std2::string s("abc");
  mut s.insert(4, "x");
}

// "é" is two bytes, at positions 1 and 2.
void insert_split() safe {
  std2::string s("aéb");
  mut s.insert(2, "x");
}

// The position is checked even when nothing would be inserted.
void insert_empty() safe {
  std2::string s{};
  mut s.insert(1, "");
}

void insert_pair() safe {
  std2::u16string s(u"\U0001f600");
  mut s.insert(1, u"x");
}

void erase_range() safe {
  std2::string s("abc");
  mut s.erase(4);
}

void erase_start() safe {
  std2::string s("aéb");
  mut s.erase(2, 1);
}

void erase_end() safe {
  std2::string s("aéb");
  mut s.erase(0, 2);
}

void replace_range() safe {
  std2::string s("abc");
  mut s.replace(4, 0, "x");
}

void replace_split() safe {
  std2::string s("a€b");
  mut s.replace(1, 2, "x");
}

void substr_range() safe {
  std2::string s("abc");
  s.substr(4);
}

void substr_split() safe {
  std2::string s("aéb");
  s.substr(2);
}

void push_surrogate() safe {
  std2::string s{};
  mut s.push(char32_t(0xd800));
}

void push_low_surrogate() safe {
  std2::string s{};
  mut s.push(char32_t(0xdfff));
}

void push_large() safe {
  std2::string s{};
  mut s.push(char32_t(0x110000));
}

// 2^62 + 1 four-byte units: the size in bytes wraps.
void capacity() safe {
  std2::u32string s{};
  mut s.reserve((std::size_t(1) << 62) + 1);
}

void no_memory() safe {
  std2::string s{};
  mut s.reserve(std::size_t(1) << 62);
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe {
    if (is(mode, "utf")) utf();
    if (is(mode, "insert-range")) insert_range();
    if (is(mode, "insert-split")) insert_split();
    if (is(mode, "insert-empty")) insert_empty();
    if (is(mode, "insert-pair")) insert_pair();
    if (is(mode, "erase-range")) erase_range();
    if (is(mode, "erase-start")) erase_start();
    if (is(mode, "erase-end")) erase_end();
    if (is(mode, "replace-range")) replace_range();
    if (is(mode, "replace-split")) replace_split();
    if (is(mode, "substr-range")) substr_range();
    if (is(mode, "substr-split")) substr_split();
    if (is(mode, "push-surrogate")) push_surrogate();
    if (is(mode, "push-low-surrogate")) push_low_surrogate();
    if (is(mode, "push-large")) push_large();
    if (is(mode, "capacity")) capacity();
    if (is(mode, "no-memory")) no_memory();
  }
  return 0;
}
