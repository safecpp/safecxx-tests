// Translated from rust-lang/rust library/alloctests/tests/str.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 4 of the file's 137 tests: test_lines, test_splitator,
// test_split_char_iterator and test_split_char_iterator_no_trailing. What
// was not translated from str.rs is listed in str-slice.pass.cpp.
//
// Rust collects an iterator into a Vec and compares it with an array; here
// next() is called until it gives none and each piece is compared in turn.
// A char separator is written as the text of that char, since std2 splits at
// a separator text.
//
// Assertions left out: in test_split_char_iterator, the eight that reverse
// the iterator or split at a closure (std2 has neither); in
// test_split_char_iterator_no_trailing, the split_terminator one (std2 has
// no such function).
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

// The pieces of data split at sep are exactly `expected`.
void split_is(sv data, sv sep, const [sv; dyn]^ expected) safe {
  auto it = data.split(sep);
  std::size_t n = 0;
  for (;;) {
    auto piece = mut it.next();
    if (piece.is_none()) break;
    CHECK(n < (*expected)~length);
    CHECK((rel piece).or_panic() == expected[n]);
    ++n;
  }
  CHECK_EQ(n, (*expected)~length);
}

void lines_are(sv data, const [sv; dyn]^ expected) safe {
  auto it = data.lines();
  std::size_t n = 0;
  for (;;) {
    auto line = mut it.next();
    if (line.is_none()) break;
    CHECK(n < (*expected)~length);
    CHECK((rel line).or_panic() == expected[n]);
    ++n;
  }
  CHECK_EQ(n, (*expected)~length);
}

void test_split_char_iterator() safe {
  sv data = "\nMäry häd ä little lämb\nLittle lämb\n";

  std2::vector<sv> by_space { sv("\nMäry"), sv("häd"), sv("ä"), sv("little"), sv("lämb\nLittle"), sv("lämb\n") };
  split_is(data, " ", by_space.slice());

  // Unicode
  std2::vector<sv> by_a { sv("\nM"), sv("ry h"), sv("d "), sv(" little l"), sv("mb\nLittle l"), sv("mb\n") };
  split_is(data, "ä", by_a.slice());
}

void test_split_char_iterator_no_trailing() safe {
  sv data = "\nMäry häd ä little lämb\nLittle lämb\n";

  std2::vector<sv> split { sv(""), sv("Märy häd ä little lämb"), sv("Little lämb"), sv("") };
  split_is(data, "\n", split.slice());
}

void test_lines() safe {
  std2::vector<sv> none{};
  lines_are("", none.slice());
  std2::vector<sv> one_empty { sv("") };
  lines_are("\n", one_empty.slice());
  std2::vector<sv> second { sv(""), sv("2nd") };
  lines_are("\n2nd", second.slice());
  lines_are("\r\n", one_empty.slice());
  std2::vector<sv> bare { sv("bare\r") };
  lines_are("bare\r", bare.slice());
  std2::vector<sv> bare_cr { sv("bare\rcr") };
  lines_are("bare\rcr", bare_cr.slice());
  std2::vector<sv> text { sv("Text"), sv("\r") };
  lines_are("Text\n\r", text.slice());
  std2::vector<sv> lamb { sv(""), sv("Märy häd ä little lämb"), sv(""), sv("Little lämb") };
  lines_are("\nMäry häd ä little lämb\n\r\nLittle lämb\n", lamb.slice());
  lines_are("\r\nMäry häd ä little lämb\n\nLittle lämb", lamb.slice());
}

void test_splitator() safe {
  std2::vector<sv> a { sv("--1233345--") };
  split_is("--1233345--", "12345", a.slice());
  std2::vector<sv> b { sv("abc"), sv("hello"), sv("there") };
  split_is("abc::hello::there", "::", b.slice());
  std2::vector<sv> c { sv(""), sv("hello"), sv("there") };
  split_is("::hello::there", "::", c.slice());
  std2::vector<sv> d { sv("hello"), sv("there"), sv("") };
  split_is("hello::there::", "::", d.slice());
  std2::vector<sv> e { sv(""), sv("hello"), sv("there"), sv("") };
  split_is("::hello::there::", "::", e.slice());
  std2::vector<sv> f { sv("ประเทศไทย"), sv("Việt Nam") };
  split_is("ประเทศไทย中华Việt Nam", "中华", f.slice());
  std2::vector<sv> g { sv(""), sv("XXX"), sv("YYY"), sv("") };
  split_is("zzXXXzzYYYzz", "zz", g.slice());
  std2::vector<sv> h { sv("zz"), sv("zYYYz") };
  split_is("zzXXXzYYYz", "XXX", h.slice());
  split_is(".XXX.YYY.", ".", g.slice());
  std2::vector<sv> i { sv("") };
  split_is("", ".", i.slice());
  std2::vector<sv> j { sv(""), sv("") };
  split_is("zz", "zz", j.slice());
  std2::vector<sv> k { sv("ok") };
  split_is("ok", "z", k.slice());
  std2::vector<sv> l { sv(""), sv("z") };
  split_is("zzz", "zz", l.slice());
  std2::vector<sv> m { sv(""), sv(""), sv("z") };
  split_is("zzzzz", "zz", m.slice());
}

int main() safe {
  test_split_char_iterator();
  test_split_char_iterator_no_trailing();
  test_lines();
  test_splitator();
  return 0;
}
