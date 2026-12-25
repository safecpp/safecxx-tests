// What string::resize and the string_view shorteners refuse: splitting a
// character, a fill that is part of one, and more than the size.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: not --crash %t resize-split 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t resize-fill 2>&1 | FileCheck %s --check-prefix=FILL
// RUN: not --crash %t resize-fill16 2>&1 | FileCheck %s --check-prefix=FILL
// RUN: not --crash %t prefix 2>&1 | FileCheck %s --check-prefix=PREFIX
// RUN: not --crash %t suffix 2>&1 | FileCheck %s --check-prefix=SUFFIX
// RUN: not --crash %t suffix-split 2>&1 | FileCheck %s --check-prefix=VIEWSPLIT
// SPLIT: string resize splits a character
// FILL: string resize with a code unit that is not a whole character
// PREFIX: substr position is out of range
// SUFFIX: remove_suffix of more than the size
// VIEWSPLIT: substr splits a character

#include <cstring>

#feature on safety
#include <std2.h>

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  std2::string s("h\u00e9");
  std2::string_view v("h\u00e9");
  std2::u16string w{};
  unsafe { if (!std::strcmp(mode, "resize-split")) mut s.resize(2); }
  unsafe { if (!std::strcmp(mode, "resize-fill")) mut s.resize(9, '\xc3'); }
  unsafe { if (!std::strcmp(mode, "resize-fill16")) mut w.resize(1, char16_t(0xd800)); }
  unsafe { if (!std::strcmp(mode, "prefix")) mut v.remove_prefix(4); }
  unsafe { if (!std::strcmp(mode, "suffix")) mut v.remove_suffix(4); }
  unsafe { if (!std::strcmp(mode, "suffix-split")) mut v.remove_suffix(1); }
}
