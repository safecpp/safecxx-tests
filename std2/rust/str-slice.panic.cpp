// Translated from rust-lang/rust library/alloctests/tests/str.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 14 of the file's #[should_panic] tests: test_slice_fail, the
// index_fail test of the panic_cases modules rangefrom_len, range_len_len,
// rangeinclusive_len_len and the seven `boundary` modules, both
// test_str_slice*_rangetoinclusive_notok tests and
// test_split_at_boundscheck. Rust unwinds with its own messages; std2
// aborts with "substr position is out of range" or "substr splits a
// character", which is what is checked.
//
// Not translated:
//   - a deliberate std2 difference, C++ spelling (7): substr takes a start
//     and a length and clips the length to the end, as std::string_view's
//     does, so a range that only ends past the end is not an error. That
//     covers index_fail of rangeto_len (..7), rangetoinclusive_len (..=6),
//     rangeinclusive_len (0..=6), rangeinclusive_exhausted, the two
//     `overflow` modules, and test_slice_fail_truncated_1.
//   - no way to write it (2): a range whose end is before its start
//     (range_neg_width 4..3, rangeinclusive_neg_width 4..=2).
//   - std2 has no &mut str (every index_mut_fail twin).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t
// RUN: %t
// RUN: not --crash %t test_slice_fail 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t rangefrom_len 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t range_len_len 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t rangeinclusive_len_len 2>&1 | FileCheck %s --check-prefix=RANGE
// RUN: not --crash %t boundary_range_1 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_range_2 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_rangefrom 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_rangeto 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_rangeinclusive_1 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_rangeinclusive_2 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t boundary_rangetoinclusive 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t test_str_slice_rangetoinclusive_notok 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t test_str_slicemut_rangetoinclusive_notok 2>&1 | FileCheck %s --check-prefix=SPLIT
// RUN: not --crash %t test_split_at_boundscheck 2>&1 | FileCheck %s --check-prefix=SPLIT
// RANGE: substr position is out of range
// SPLIT: substr splits a character

#include <cstring>

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

bool is(const char* mode, const char* want) { return std::strcmp(mode, want) == 0; }

void test_slice_fail() safe {
  sv("中华Việt Nam").substr(0, 2);   // [0..2]
}

void rangefrom_len() safe { sv("abcdef").substr(7); }            // [7..]
void range_len_len() safe { sv("abcdef").substr(7, 0); }         // [7..7]
void rangeinclusive_len_len() safe { sv("abcdef").substr(7, 0); }   // [7..=6]

// mod boundary
constexpr std::size_t BAD_START = 4;
constexpr std::size_t GOOD_START = 3;
constexpr std::size_t BAD_END = 6;
constexpr std::size_t GOOD_END = 7;
constexpr std::size_t BAD_END_INCL = BAD_END - 1;
constexpr std::size_t GOOD_END_INCL = GOOD_END - 1;

std2::string_view/static DATA() safe { return "abcαβγ"; }

void boundary_range_1() safe { DATA().substr(BAD_START, GOOD_END - BAD_START); }
void boundary_range_2() safe { DATA().substr(GOOD_START, BAD_END - GOOD_START); }
void boundary_rangefrom() safe { DATA().substr(BAD_START); }
void boundary_rangeto() safe { DATA().substr(0, BAD_END); }
void boundary_rangeinclusive_1() safe { DATA().substr(BAD_START, GOOD_END_INCL - BAD_START + 1); }
void boundary_rangeinclusive_2() safe { DATA().substr(GOOD_START, BAD_END_INCL - GOOD_START + 1); }
void boundary_rangetoinclusive() safe { DATA().substr(0, BAD_END_INCL + 1); }

void test_str_slice_rangetoinclusive_notok() safe {
  sv s = "abcαβγ";
  s.substr(0, 3 + 1);   // [..=3]
}

void test_str_slicemut_rangetoinclusive_notok() safe {
  std2::string s("abcαβγ");
  s.substr(0, 3 + 1);
}

void test_split_at_boundscheck() safe {
  sv s = "ศไทย中华Việt Nam";
  s.substr(0, 1);       // split_at(1)
}

int main(int argc, char** argv) safe {
  unsafe { const char* mode = argc > 1 ? argv[1] : ""; }
  unsafe {
    if (is(mode, "test_slice_fail")) test_slice_fail();
    if (is(mode, "rangefrom_len")) rangefrom_len();
    if (is(mode, "range_len_len")) range_len_len();
    if (is(mode, "rangeinclusive_len_len")) rangeinclusive_len_len();
    if (is(mode, "boundary_range_1")) boundary_range_1();
    if (is(mode, "boundary_range_2")) boundary_range_2();
    if (is(mode, "boundary_rangefrom")) boundary_rangefrom();
    if (is(mode, "boundary_rangeto")) boundary_rangeto();
    if (is(mode, "boundary_rangeinclusive_1")) boundary_rangeinclusive_1();
    if (is(mode, "boundary_rangeinclusive_2")) boundary_rangeinclusive_2();
    if (is(mode, "boundary_rangetoinclusive")) boundary_rangetoinclusive();
    if (is(mode, "test_str_slice_rangetoinclusive_notok")) test_str_slice_rangetoinclusive_notok();
    if (is(mode, "test_str_slicemut_rangetoinclusive_notok")) test_str_slicemut_rangetoinclusive_notok();
    if (is(mode, "test_split_at_boundscheck")) test_split_at_boundscheck();
  }
  return 0;
}
