// std2 string and string_view operations: searching (find, rfind, contains,
// starts_with, ends_with), substr, and editing a string in place (insert,
// erase, clear, reserve, +=). Positions count code units, and a cut that
// would split a character panics instead of producing malformed text.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// RUN: not --crash %t split 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t range 2>&1 | FileCheck %s --check-prefix=RANGE

#feature on safety
#include <std2.h>

void show(std2::string_view label, std2::string_view s) safe {
  unsafe { printf("%.*s [%.*s]\n", (int)label.size(), label.data(), (int)s.size(), s.data()); }
}

void num(std2::string_view label, std::size_t n) safe {
  if (n == std2::string_view::npos) unsafe { printf("%.*s npos\n", (int)label.size(), label.data()); }
  else unsafe { printf("%.*s %zu\n", (int)label.size(), label.data(), n); }
}

int main(int argc, char** argv) safe {
  std2::string_view text = "one two one";

  num("find", text.find("one"));
  // CHECK: find 0
  num("find from", text.find("one", 1));
  // CHECK: find from 8
  num("find missing", text.find("three"));
  // CHECK: find missing npos
  num("find empty", text.find(""));
  // CHECK: find empty 0
  num("find long", text.find("one two one two"));
  // CHECK: find long npos
  num("rfind", text.rfind("one"));
  // CHECK: rfind 8
  num("rfind missing", text.rfind("x"));
  // CHECK: rfind missing npos
  unsafe {
    printf("tests %d %d %d %d %d %d\n", text.contains("two"), text.contains("owt"),
           text.starts_with("one "), text.starts_with("two"),
           text.ends_with(" one"), text.ends_with("two"));
  }
  // CHECK: tests 1 0 1 0 1 0
  unsafe { printf("ne %d %d\n", text != "one", text != "one two one"); }
  // CHECK: ne 1 0

  show("substr", text.substr(4, 3));
  // CHECK: substr [two]
  show("substr tail", text.substr(8));
  // CHECK: substr tail [one]
  show("substr clipped", text.substr(8, 100));
  // CHECK: substr clipped [one]
  show("substr end", text.substr(11));
  // CHECK: substr end []

  // "é" is two code units, so position 2 is inside it.
  std2::string_view accented = "h\xc3\xa9llo";
  unsafe { printf("boundary %d %d %d\n", accented.is_char_boundary(1), accented.is_char_boundary(2), accented.is_char_boundary(6)); }
  // CHECK: boundary 1 0 1
  show("substr char", accented.substr(1, 2));
  // CHECK: substr char [{{..}}]

  std2::string s("hello");
  mut s += " world";
  show("append", s);
  // CHECK: append [hello world]
  mut s.insert(5, ",");
  show("insert", s);
  // CHECK: insert [hello, world]
  mut s.insert(0, ">> ");
  mut s.insert(s.size(), "!");
  show("insert ends", s);
  // CHECK: insert ends [>> hello, world!]
  mut s.erase(0, 3);
  show("erase", s);
  // CHECK: erase [hello, world!]
  mut s.erase(5);
  show("erase tail", s);
  // CHECK: erase tail [hello]
  num("string find", s.find("ll"));
  // CHECK: string find 2
  show("string substr", s.substr(1, 3));
  // CHECK: string substr [ell]
  unsafe { printf("string tests %d %d %d %d\n", s.starts_with("he"), s.ends_with("lo"), s.contains("z"), s.empty()); }
  // CHECK: string tests 1 1 0 0

  // Appends grow the capacity geometrically, and reserve is kept.
  std2::string grown{};
  mut grown.reserve(64);
  for (int i = 0; i < 40; ++i) mut grown += "ab";
  unsafe { printf("grown %zu %d\n", grown.size(), grown.capacity() >= 80); }
  // CHECK: grown 80 1
  mut grown.clear();
  unsafe { printf("cleared %zu %d %d\n", grown.size(), grown.empty(), grown.capacity() >= 80); }
  // CHECK: cleared 0 1 1

  if (argc > 1) {
    unsafe { bool split = argv[1][0] == 's'; }
    if (split) {
      // SPLIT: substr splits a character
      show("bad", accented.substr(0, 2));
    } else {
      // RANGE: substr position is out of range
      show("bad", text.substr(12));
    }
  }
  return 0;
}
