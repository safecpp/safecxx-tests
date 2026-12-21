// Translated from rust-lang/rust library/alloctests/tests/string.rs at
// commit 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 8 of the file's 14 #[should_panic] tests:
// test_split_off_past_end, test_split_off_mid_char,
// test_str_truncate_split_codepoint, remove_bad, insert_bad1, insert_bad2,
// test_replace_range_start_char_boundary and
// test_replace_range_end_char_boundary. Rust unwinds with its own messages;
// std2 aborts with the messages checked below. The std2 spellings are the
// ones string.pass.cpp lists.
//
// Not translated (6):
//   - test_drain_start_overflow and test_drain_end_overflow (2), which
//     string.pass.cpp lists with the functions std2 lacks.
//   - a deliberate std2 difference, C++ spelling (2):
//     test_replace_range_out_of_bounds (5..6 of "12345") and
//     test_replace_range_inclusive_out_of_bounds (5..=5). replace takes a
//     start and a length and clips the length to the end, as std::string's
//     does, so a range that starts at the end and only ends past it is an
//     insertion at the end.
//   - no way to write it (2): test_replace_range_start_overflow and
//     test_replace_range_end_overflow use bounds that overflow usize; std2
//     takes a start and a length.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t test_split_off_past_end 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t test_split_off_mid_char 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t test_str_truncate_split_codepoint 2>&1 | FileCheck %s --check-prefix=ERASE
// RUN: not --crash %t remove_bad 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t insert_bad1 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t insert_bad2 2>&1 | FileCheck %s --check-prefix=INSERT
// RUN: not --crash %t test_replace_range_start_char_boundary 2>&1 | FileCheck %s --check-prefix=ERASE
// RUN: not --crash %t test_replace_range_end_char_boundary 2>&1 | FileCheck %s --check-prefix=ERASE
// RANGE: substr position is out of range
// SPLIT: substr splits a character
// ERASE: string erase splits a character
// INSERT: string insert position is out of range or splits a character

#include <cstring>

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

bool is(const char* mode, const char* want) { return std::strcmp(mode, want) == 0; }

// String::split_off
std2::string split_off(std2::string^ s, std::size_t at) safe {
  std2::string tail(s.substr(at));
  s.erase(at);
  return rel tail;
}

// String::remove: the character at idx, removed.
char32_t remove(std2::string^ s, std::size_t idx) safe {
  auto chars = s.substr(idx).chars();
  char32_t c = mut chars.next().or_panic();
  std::size_t width = chars.position();
  s.erase(idx, width);
  return c;
}

void test_split_off_past_end() safe {
  sv orig = "Hello, world!";
  std2::string split(orig);
  split_off(^split, orig.size() + 1);
}

void test_split_off_mid_char() safe {
  std2::string shan("山");
  split_off(^shan, 1);
}

void test_str_truncate_split_codepoint() safe {
  std2::string s("ü");   // ü
  mut s.erase(1);             // truncate(1)
}

void remove_bad() safe {
  std2::string s("ศ");
  remove(^s, 1);
}

void insert_bad1() safe {
  std2::string s("");
  mut s.insert(1, "t");
}

void insert_bad2() safe {
  std2::string s("ệ");
  mut s.insert(1, "t");
}

void test_replace_range_start_char_boundary() safe {
  std2::string s("Hello, 世界!");
  mut s.replace(8, std2::string::npos, "");   // 8..
}

void test_replace_range_end_char_boundary() safe {
  std2::string s("Hello, 世界!");
  mut s.replace(0, 8, "");                    // ..8
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe {
    if (is(mode, "test_split_off_past_end")) test_split_off_past_end();
    if (is(mode, "test_split_off_mid_char")) test_split_off_mid_char();
    if (is(mode, "test_str_truncate_split_codepoint")) test_str_truncate_split_codepoint();
    if (is(mode, "remove_bad")) remove_bad();
    if (is(mode, "insert_bad1")) insert_bad1();
    if (is(mode, "insert_bad2")) insert_bad2();
    if (is(mode, "test_replace_range_start_char_boundary")) test_replace_range_start_char_boundary();
    if (is(mode, "test_replace_range_end_char_boundary")) test_replace_range_end_char_boundary();
  }
  return 0;
}
