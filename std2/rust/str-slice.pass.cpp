// Translated from rust-lang/rust library/alloctests/tests/str.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 23 of the file's 137 tests: slicing and the views of a string's
// units (test_collect, test_into_bytes, test_unsafe_slice, slice_index's
// simple_ascii, simple_unicode and simple_big, the `pass` test of each of
// the 9 panic_cases modules that have good ranges, both
// test_str_slice*_rangetoinclusive_ok tests, test_is_char_boundary,
// test_as_bytes, test_as_ptr, vec_str_conversions, test_split_at,
// test_str_container). Their should_panic companions are in
// str-slice.panic.cpp.
//
// A Rust range a..b is substr(a, b - a); a..=b is substr(a, b - a + 1). Of
// assert_range_eq's six forms only indexing has a std2 counterpart: get and
// get_mut (which give None), the unchecked forms and &mut str do not, so
// each assert_range_eq is one CHECK, and the `get(bad) == None` assertions of
// the panic_cases `pass` tests are left out.
//
// Not translated from str.rs, here or in the other str-* files (76 tests):
//   - std2 has no such function (37): the concat and join tests (7),
//     test_replacen, test_replace and its four 2a-2d variants,
//     test_replace_pattern (std2's replace is by position), the
//     trim_*_matches tests (3), test_split_at_mut, test_copy_from_str and
//     its should_panic twin, test_splitn_char_iterator,
//     test_split_char_iterator_inclusive and its _rev, test_rsplit,
//     test_rsplitn, test_rsplitn_char_iterator, test_split_once,
//     test_rsplit_once, test_split_whitespace, test_empty_match_indices,
//     test_bool_from_str, test_str_default, test_repeat, test_into_string,
//     test_box_slice_clone, test_cow_from, the three utf16 tests,
//     floor_char_boundary, ceil_char_boundary, test_as_bytes_fail (it tests
//     an unwinding panic).
//   - Unicode case mapping, where std2's is ASCII only (5): to_lowercase,
//     to_uppercase, word_to_titlecase, to_casefold_unnormalized, and the
//     two *case_rev_iterator tests count as iterator adaptors below.
//   - iterator adaptors and reverse iteration (14): test_iterator_advance,
//     test_rev_iterator, test_to_lowercase_rev_iterator,
//     test_to_uppercase_rev_iterator, test_chars_rev_decoding,
//     test_iterator_clone, test_chars_debug, test_bytes_revator,
//     test_bytesator_nth, test_char_indices_revator, test_char_indices_last,
//     test_rev_split_char_iterator_no_trailing, test_is_whitespace, trim_ws
//     (both take a closure over chars).
//   - the pattern and searcher API (the `pattern` module and its generated
//     tests, cmp_search_to_vec, str_searcher_empty_needle_after_done,
//     different_str_pattern_forwarding_lifetimes) (about 12).
//   - formatting and escapes (4): test_escape_unicode, test_escape_debug,
//     test_escape_default, test_str_escapes.
//   - const evaluation and language tests (4): test_const_is_utf8,
//     const_from_utf8_mostly_ascii, const_str_ptr, test_str_multiline.
//   - the two tests of the assert_range_eq macro itself.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;
// s[a..b]
sv range(sv s, std::size_t a, std::size_t b) safe { return s.substr(a, b - a); }

void test_collect() safe {
  sv empty = "";
  std2::string s{};
  auto ec = empty.chars();
  for (;;) {
    auto c = mut ec.next();
    if (c.is_none()) break;
    mut s.push((rel c).or_panic());
  }
  CHECK(empty == s.str());
  sv data = "ประเทศไทย中";
  std2::string t{};
  auto dc = data.chars();
  for (;;) {
    auto c = mut dc.next();
    if (c.is_none()) break;
    mut t.push((rel c).or_panic());
  }
  CHECK(data == t.str());
}

void test_into_bytes() safe {
  std2::string data("asdf");
  const [char; dyn]^ buf = data.slice();
  CHECK_EQ((*buf)~length, 4u);
  CHECK_EQ(buf[0], 'a');
  CHECK_EQ(buf[1], 's');
  CHECK_EQ(buf[2], 'd');
  CHECK_EQ(buf[3], 'f');
}

std2::string a_million_letter_a() safe {
  int i = 0;
  std2::string rs{};
  while (i < 100000) {
    mut rs += "aaaaaaaaaa";
    i += 1;
  }
  return rel rs;
}

std2::string half_a_million_letter_a() safe {
  int i = 0;
  std2::string rs{};
  while (i < 100000) {
    mut rs += "aaaaa";
    i += 1;
  }
  return rel rs;
}

void test_unsafe_slice() safe {
  CHECK(sv("ab") == range("abc", 0, 2));
  CHECK(sv("bc") == range("abc", 1, 3));
  CHECK(sv("") == range("abc", 1, 1));
  std2::string letters = a_million_letter_a();
  CHECK(half_a_million_letter_a().str() == range(letters, 0, 500000));
}

void simple_ascii() safe {
  CHECK(sv("abc").substr(0) == sv("abc"));

  CHECK(range("abc", 0, 2) == sv("ab"));
  CHECK(sv("abc").substr(0, 1 + 1) == sv("ab"));       // 0..=1
  CHECK(sv("abc").substr(0, 2) == sv("ab"));           // ..2
  CHECK(sv("abc").substr(0, 1 + 1) == sv("ab"));       // ..=1

  CHECK(range("abc", 1, 3) == sv("bc"));
  CHECK(sv("abc").substr(1, 2 - 1 + 1) == sv("bc"));   // 1..=2
  CHECK(range("abc", 1, 1) == sv(""));
  CHECK(sv("abc").substr(1, 0) == sv(""));             // 1..=0
}

void simple_unicode() safe {
  // 日本
  CHECK(sv("日本").substr(0) == sv("日本"));

  CHECK(range("日本", 0, 3) == sv("日"));
  CHECK(sv("日本").substr(0, 2 + 1) == sv("日"));   // 0..=2
  CHECK(sv("日本").substr(0, 3) == sv("日"));       // ..3
  CHECK(sv("日本").substr(0, 2 + 1) == sv("日"));   // ..=2

  CHECK(range("日本", 3, 6) == sv("本"));
  CHECK(sv("日本").substr(3, 5 - 3 + 1) == sv("本"));   // 3..=5
  CHECK(sv("日本").substr(3) == sv("本"));              // 3..

  sv data = "ประเทศไทย中华";
  CHECK(range(data, 0, 3) == sv("ป"));
  CHECK(range(data, 3, 6) == sv("ร"));
  CHECK(range(data, 3, 3) == sv(""));
  CHECK(range(data, 30, 33) == sv("华"));

  /*0: 中
    3: 华
    6: V
    7: i
    8: ệ
   11: t
   12:
   13: N
   14: a
   15: m */
  sv ss = "中华Việt Nam";
  CHECK(range(ss, 3, 6) == sv("华"));
  CHECK(range(ss, 6, 16) == sv("Việt Nam"));
  CHECK(ss.substr(6, 15 - 6 + 1) == sv("Việt Nam"));   // 6..=15
  CHECK(ss.substr(6) == sv("Việt Nam"));               // 6..

  CHECK(range(ss, 0, 3) == sv("中"));
  CHECK(range(ss, 3, 7) == sv("华V"));
  CHECK(ss.substr(3, 6 - 3 + 1) == sv("华V"));         // 3..=6
  CHECK(range(ss, 3, 3) == sv(""));
  CHECK(ss.substr(3, 0) == sv(""));                    // 3..=2
}

std2::string a_million_letter_x() safe {
  int i = 0;
  std2::string rs{};
  while (i < 100000) {
    mut rs += "华华华华华华华华华华";
    i += 1;
  }
  return rel rs;
}

std2::string half_a_million_letter_x() safe {
  int i = 0;
  std2::string rs{};
  while (i < 100000) {
    mut rs += "华华华华华";
    i += 1;
  }
  return rel rs;
}

void simple_big() safe {
  std2::string letters = a_million_letter_x();
  CHECK(range(letters, 0, 3 * 500000) == half_a_million_letter_x().str());
}

// The `good` ranges of each panic_cases module's `pass` test.
namespace rangefrom_len { void pass() safe { CHECK(sv("abcdef").substr(6) == sv("")); } }
namespace rangeto_len { void pass() safe { CHECK(sv("abcdef").substr(0, 6) == sv("abcdef")); } }
namespace rangetoinclusive_len { void pass() safe { CHECK(sv("abcdef").substr(0, 5 + 1) == sv("abcdef")); } }
namespace rangeinclusive_len { void pass() safe { CHECK(sv("abcdef").substr(0, 5 - 0 + 1) == sv("abcdef")); } }
namespace range_len_len { void pass() safe { CHECK(range("abcdef", 6, 6) == sv("")); } }
namespace rangeinclusive_len_len { void pass() safe { CHECK(sv("abcdef").substr(6, 0) == sv("")); } }
namespace rangeinclusive_exhausted {
void pass() safe {
  CHECK(sv("abcdef").substr(0, 5 - 0 + 1) == sv("abcdef"));
  // An exhausted 0..=5 is the empty range at its end.
  CHECK(sv("abcdef").substr(6, 0) == sv(""));
}
}
namespace range_neg_width { void pass() safe { CHECK(range("abcdef", 4, 4) == sv("")); } }
namespace rangeinclusive_neg_width { void pass() safe { CHECK(sv("abcdef").substr(4, 0) == sv("")); } }

void test_str_slice_rangetoinclusive_ok() safe {
  sv s = "abcαβγ";
  CHECK(s.substr(0, 2 + 1) == sv("abc"));
  CHECK(s.substr(0, 4 + 1) == sv("abcα"));
}

void test_str_slicemut_rangetoinclusive_ok() safe {
  std2::string s("abcαβγ");
  CHECK(s.substr(0, 2 + 1) == sv("abc"));
  CHECK(s.substr(0, 4 + 1) == sv("abcα"));
}

void test_is_char_boundary() safe {
  sv s = "ศไทย中华Việt Nam β-release 🐱123";
  CHECK(s.is_char_boundary(0));
  CHECK(s.is_char_boundary(s.size()));
  CHECK(!s.is_char_boundary(s.size() + 1));
  auto it = s.chars();
  for (;;) {
    std::size_t i = it.position();
    auto ch = mut it.next();
    if (ch.is_none()) break;
    std::size_t len = it.position() - i;
    // ensure character locations are boundaries and continuation bytes are not
    CHECK(s.is_char_boundary(i));
    for (std::size_t j = 1; j < len; ++j)
      CHECK(!s.is_char_boundary(i + j));
  }
}

void test_as_bytes() safe {
  // no null
  unsigned char v[28] = {
    224, 184, 168, 224, 185, 132, 224, 184, 151, 224, 184, 162, 228, 184, 173, 229, 141, 142,
    86, 105, 225, 187, 135, 116, 32, 78, 97, 109,
  };
  CHECK_EQ((*sv("").slice())~length, 0u);
  const [char; dyn]^ abc = sv("abc").slice();
  CHECK_EQ((*abc)~length, 3u);
  CHECK(abc[0] == 'a' && abc[1] == 'b' && abc[2] == 'c');
  const [char; dyn]^ units = sv("ศไทย中华Việt Nam").slice();
  CHECK_EQ((*units)~length, 28u);
  for (std::size_t i = 0; i < 28; ++i)
    CHECK_EQ(static_cast<unsigned char>(units[i]), v[i]);
}

void test_as_ptr() safe {
  unsafe {
    const char* buf = sv("hello").data();
    CHECK_EQ(*(buf + 0), 'h');
    CHECK_EQ(*(buf + 1), 'e');
    CHECK_EQ(*(buf + 2), 'l');
    CHECK_EQ(*(buf + 3), 'l');
    CHECK_EQ(*(buf + 4), 'o');
  }
}

void vec_str_conversions() safe {
  std2::string s1("All mimsy were the borogoves");

  std2::vector<char> v{};
  mut v.append_range(s1.slice());
  std2::string s2(std2::checked_string_view(v.slice()).or_panic());
  std::size_t i = 0;
  std::size_t n1 = s1.size();
  std::size_t n2 = v.size();
  CHECK_EQ(n1, n2);
  while (i < n1) {
    char a = s1.slice()[i];
    char b = s2.slice()[i];
    CHECK_EQ(a, b);
    i += 1;
  }
}

void test_split_at() safe {
  sv s = "ศไทย中华Việt Nam";
  auto it = s.chars();
  for (;;) {
    std::size_t index = it.position();
    if (mut it.next().is_none()) break;
    sv a = s.substr(0, index);
    sv b = s.substr(index);
    CHECK(s.substr(0, a.size()) == a);
    CHECK(s.substr(a.size()) == b);
  }
  sv a = s.substr(0, s.size());
  sv b = s.substr(s.size());
  CHECK(a == s);
  CHECK(b == sv(""));
}

std::size_t sum_len(const [sv; dyn]^ v) safe {
  std::size_t total = 0;
  for (std::size_t i = 0; i < (*v)~length; ++i)
    total += v[i].size();
  return total;
}

void test_str_container() safe {
  sv s = "01234";
  std2::vector<sv> three{};
  mut three.push_back("012");
  mut three.push_back("");
  mut three.push_back("34");
  CHECK_EQ(5u, sum_len(three.slice()));
  std2::vector<sv> four{};
  mut four.push_back("01");
  mut four.push_back("2");
  mut four.push_back("34");
  mut four.push_back("");
  CHECK_EQ(5u, sum_len(four.slice()));
  std2::vector<sv> one{};
  mut one.push_back(s);
  CHECK_EQ(5u, sum_len(one.slice()));
}

int main() safe {
  test_collect();
  test_into_bytes();
  test_unsafe_slice();
  simple_ascii();
  simple_unicode();
  simple_big();
  rangefrom_len::pass();
  rangeto_len::pass();
  rangetoinclusive_len::pass();
  rangeinclusive_len::pass();
  range_len_len::pass();
  rangeinclusive_len_len::pass();
  rangeinclusive_exhausted::pass();
  range_neg_width::pass();
  rangeinclusive_neg_width::pass();
  test_str_slice_rangetoinclusive_ok();
  test_str_slicemut_rangetoinclusive_ok();
  test_is_char_boundary();
  test_as_bytes();
  test_as_ptr();
  vec_str_conversions();
  test_split_at();
  test_str_container();
  return 0;
}
