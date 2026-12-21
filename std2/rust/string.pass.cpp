// Translated from rust-lang/rust library/alloctests/tests/string.rs at
// commit 7814736, with four tests from library/coretests/tests/ascii.rs
// (test_to_ascii_uppercase, test_to_ascii_lowercase,
// test_make_ascii_lower_case, test_make_ascii_upper_case) and one from
// library/coretests/tests/char.rs (test_encode_utf8). The originals are
// licensed under MIT or Apache-2.0; this translation is under the same
// terms.
//
// Carries 24 of string.rs's 61 tests: test_from_utf8, test_push_str,
// test_add_assign, test_push, test_pop, test_split_off_empty,
// test_split_off_ascii, test_split_off_unicode, test_str_truncate,
// test_str_clear, test_str_add, remove, insert, test_slicing,
// test_simple_types, test_drain, test_replace_range,
// test_replace_range_inclusive_range, test_replace_range_empty,
// test_replace_range_unbounded, test_extend_ref, test_reserve_exact,
// test_from_char, test_str_concat. The should_panic tests are in
// string.panic.cpp.
//
// std2 spellings used: push_str is append; pop is pop_back; truncate(n) is
// erase(n); split_off(n) is a copy of substr(n) followed by erase(n);
// remove(i) is erase of the character at i, read first with chars();
// insert of a char is insert of its text; drain(a..b) and
// replace_range(a..b, t) are erase(a, b - a) and replace(a, b - a, t);
// reserve_exact(extra) is reserve(size + extra); extend with chars is a
// push of each.
//
// Assertions left out:
//   - test_from_utf8: the four on the error value (as_bytes, clone,
//     into_bytes, valid_up_to). std2 reports only that the bytes are not
//     UTF-8.
//   - test_simple_types: `("hi".to_string()).to_string()`, a string's own
//     to_string.
//
// Not translated from string.rs (37 tests):
//   - a deliberate std2 difference (1): test_str_truncate_invalid_len.
//     Rust's truncate past the end does nothing; std2's erase at a position
//     past the end panics, as an out-of-range position does everywhere.
//   - std2 has no such function (24): test_from_str, test_from_cow_str,
//     test_unsized_to_string, test_from_utf8_lossy,
//     test_fromutf8error_into_lossy, test_from_utf16, test_utf16_invalid,
//     test_from_utf16_lossy, test_push_bytes, test_remove_matches,
//     test_retain, test_from_iterator, test_replace_first,
//     test_replace_last, test_into_boxed_str, test_try_with_capacity,
//     test_try_reserve, test_try_reserve_exact, test_from_escaped_str,
//     test_vectors (formatting), test_replace_range_evil_start_bound and
//     _evil_end_bound (user-defined range bounds), test_drain_start_overflow
//     and test_drain_end_overflow (bounds that overflow; std2 takes a start
//     and a length).
//   - should_panic tests: see string.panic.cpp for the 8 carried and the 4
//     that are not.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

template<std::size_t N>
std2::vector<char> b(const char (&text)[N]) {
  std2::vector<char> v{};
  for (std::size_t i = 0; i + 1 < N; ++i) mut v.push_back(text[i]);
  return rel v;
}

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

void test_from_utf8() safe {
  unsafe { std2::vector<char> xs = b("hello"); }
  CHECK(std2::string(std2::checked_string_view(xs.slice()).or_panic()) == std2::string("hello"));

  std2::vector<char> ys{};
  mut ys.append_range(sv("ศไทย中华Việt Nam").slice());
  CHECK(std2::string(std2::checked_string_view(ys.slice()).or_panic()) == std2::string("ศไทย中华Việt Nam"));

  unsafe { std2::vector<char> zs = b("hello\xFF"); }
  CHECK(std2::checked_string_view(zs.slice()).is_none());
}

void test_push_str() safe {
  std2::string s{};
  mut s.append("");
  CHECK(s.substr(0) == sv(""));
  mut s.append("abc");
  CHECK(s.substr(0) == sv("abc"));
  mut s.append("ประเทศไทย中华Việt Nam");
  CHECK(s.substr(0) == sv("abcประเทศไทย中华Việt Nam"));
}

void test_add_assign() safe {
  std2::string s{};
  mut s += "";
  CHECK(s.str() == sv(""));
  mut s += "abc";
  CHECK(s.str() == sv("abc"));
  mut s += "ประเทศไทย中华Việt Nam";
  CHECK(s.str() == sv("abcประเทศไทย中华Việt Nam"));
}

void test_push() safe {
  std2::string data("ประเทศไทย中");
  mut data.push(U'华');
  mut data.push(U'b'); // 1 byte
  mut data.push(U'¢'); // 2 byte
  mut data.push(U'€'); // 3 byte
  mut data.push(U'𤭢'); // 4 byte
  CHECK(data == sv("ประเทศไทย中华b¢€𤭢"));
}

void test_pop() safe {
  std2::string data("ประเทศไทย中华b¢€𤭢");
  CHECK_EQ(mut data.pop_back().or_panic(), U'𤭢'); // 4 bytes
  CHECK_EQ(mut data.pop_back().or_panic(), U'€'); // 3 bytes
  CHECK_EQ(mut data.pop_back().or_panic(), U'¢'); // 2 bytes
  CHECK_EQ(mut data.pop_back().or_panic(), U'b'); // 1 bytes
  CHECK_EQ(mut data.pop_back().or_panic(), U'华');
  CHECK(data == sv("ประเทศไทย中"));
}

void test_split_off_empty() safe {
  sv orig = "Hello, world!";
  std2::string split(orig);
  std2::string empty = split_off(^split, orig.size());
  CHECK(empty.empty());
}

void test_split_off_ascii() safe {
  std2::string ab("ABCD");
  std::size_t orig_capacity = ab.capacity();
  std2::string cd = split_off(^ab, 2);
  CHECK(ab == sv("AB"));
  CHECK(cd == sv("CD"));
  CHECK_EQ(ab.capacity(), orig_capacity);
}

void test_split_off_unicode() safe {
  std2::string nihon("日本語");
  std::size_t orig_capacity = nihon.capacity();
  std2::string go = split_off(^nihon, sv("日本").size());
  CHECK(nihon == sv("日本"));
  CHECK(go == sv("語"));
  CHECK_EQ(nihon.capacity(), orig_capacity);
}

void test_str_truncate() safe {
  std2::string s("12345");
  mut s.erase(5);
  CHECK(s == sv("12345"));
  mut s.erase(3);
  CHECK(s == sv("123"));
  mut s.erase(0);
  CHECK(s == sv(""));

  std2::string t("12345");
  unsafe { const char* p = t.data(); }
  mut t.erase(3);
  mut t.append("6");
  unsafe { const char* p_ = t.data(); }
  unsafe { CHECK(p_ == p); }
}

void test_str_clear() safe {
  std2::string s("12345");
  mut s.clear();
  CHECK_EQ(s.size(), 0u);
  CHECK(s == sv(""));
}

void test_str_add() safe {
  std2::string a("12345");
  std2::string b = a + "2";
  std2::string c = b + "2";
  CHECK_EQ(c.size(), 7u);
  CHECK(c == sv("1234522"));
}

void remove() safe {
  std2::string s("ศไทย中华Việt Nam; foobar");
  CHECK_EQ(remove(^s, 0), U'ศ');
  CHECK_EQ(s.size(), 33u);
  CHECK(s == sv("ไทย中华Việt Nam; foobar"));
  CHECK_EQ(remove(^s, 17), U'ệ');
  CHECK(s == sv("ไทย中华Vit Nam; foobar"));
}

void insert() safe {
  std2::string s("foobar");
  mut s.insert(0, "ệ");
  CHECK(s == sv("ệfoobar"));
  mut s.insert(6, "ย");
  CHECK(s == sv("ệfooยbar"));
}

void test_slicing() safe {
  std2::string s("foobar");
  CHECK(sv("foobar") == s.substr(0));
  CHECK(sv("foo") == s.substr(0, 3));
  CHECK(sv("bar") == s.substr(3));
  CHECK(sv("oob") == s.substr(1, 4 - 1));
}

void test_simple_types() safe {
  CHECK(std2::to_string(1) == sv("1"));
  CHECK(std2::to_string(-1) == sv("-1"));
  CHECK(std2::to_string(200) == sv("200"));
  CHECK(std2::to_string(2) == sv("2"));
  CHECK(std2::to_string(true) == sv("true"));
  CHECK(std2::to_string(false) == sv("false"));
}

void test_drain() safe {
  std2::string s("αβγ");
  std2::string drained(s.substr(2, 4 - 2));
  mut s.erase(2, 4 - 2);
  CHECK(drained == sv("β"));
  CHECK(s == sv("αγ"));

  std2::string t("abcd");
  mut t.erase(0, 0);            // ..0
  CHECK(t == sv("abcd"));
  mut t.erase(0, 1);            // ..1
  CHECK(t == sv("bcd"));
  mut t.erase(3);               // 3..
  CHECK(t == sv("bcd"));
  mut t.erase(0);               // ..
  CHECK(t == sv(""));
}

void test_replace_range() safe {
  std2::string s("Hello, world!");
  mut s.replace(7, 12 - 7, "世界");
  CHECK(s == sv("Hello, 世界!"));
}

void test_replace_range_inclusive_range() safe {
  std2::string v("12345");
  mut v.replace(2, 3 - 2 + 1, "789");   // 2..=3
  CHECK(v == sv("127895"));
  mut v.replace(1, 2 - 1 + 1, "A");     // 1..=2
  CHECK(v == sv("1A895"));
}

void test_replace_range_empty() safe {
  std2::string s("12345");
  mut s.replace(1, 2 - 1, "");
  CHECK(s == sv("1345"));
}

void test_replace_range_unbounded() safe {
  std2::string s("12345");
  mut s.replace(0, std2::string::npos, "");   // ..
  CHECK(s == sv(""));
}

void test_extend_ref() safe {
  std2::string a("foo");
  char32_t chars[3] = { U'b', U'a', U'r' };
  for (int i = 0; i < 3; ++i) mut a.push(chars[i]);
  CHECK(a == sv("foobar"));
}

void test_reserve_exact() safe {
  // This is all the same as test_reserve

  std2::string s{};
  CHECK_EQ(s.capacity(), 0u);

  mut s.reserve(s.size() + 2);
  CHECK(s.capacity() >= 2u);

  for (int i = 0; i < 16; ++i) {
    mut s.push(U'0');
  }

  CHECK(s.capacity() >= 16u);
  mut s.reserve(s.size() + 16);
  CHECK(s.capacity() >= 32u);

  mut s.push(U'0');

  mut s.reserve(s.size() + 16);
  CHECK(s.capacity() >= 33u);
}

void test_from_char() safe {
  std2::string from{};
  mut from.push(U'a');
  CHECK(from == sv("a"));
  std2::string s{};
  mut s.push(U'x');
  CHECK(s == sv("x"));
}

void test_str_concat() safe {
  std2::string a("hello");
  std2::string b("world");
  std2::string s = a + b.str();
  CHECK_EQ(s.slice()[9], 'd');
}

// library/coretests/tests/ascii.rs

std2::string one(char32_t c) safe {
  std2::string s{};
  mut s.push(c);
  return rel s;
}

void test_to_ascii_uppercase() safe {
  CHECK(std2::string("url()URL()uRl()ürl").to_upper() == sv("URL()URL()URL()üRL"));
  CHECK(std2::string("hıKß").to_upper() == sv("HıKß"));

  for (char32_t i = 0; i < 501; ++i) {
    char32_t upper = (U'a' <= i && i <= U'z') ? i + U'A' - U'a' : i;
    CHECK(one(i).to_upper() == one(upper));
  }
}

void test_to_ascii_lowercase() safe {
  CHECK(std2::string("url()URL()uRl()Ürl").to_lower() == sv("url()url()url()Ürl"));
  // Dotted capital I, Kelvin sign, Sharp S.
  CHECK(std2::string("H\u0130\u212a\u00df").to_lower() == sv("h\u0130\u212a\u00df"));

  for (char32_t i = 0; i < 501; ++i) {
    char32_t lower = (U'A' <= i && i <= U'Z') ? i + U'a' - U'A' : i;
    CHECK(one(i).to_lower() == one(lower));
  }
}

// make_ascii_lowercase and make_ascii_uppercase change a value in place;
// here the value is replaced by its to_lower or to_upper. The u8 and
// Vec<u8> cases are left out (std2's functions are on strings), as is the
// last one, which changes part of a string through IndexMut.
std2::string made_lower(std2::string x) safe {
  x = x.to_lower();
  return rel x;
}

std2::string made_upper(std2::string x) safe {
  x = x.to_upper();
  return rel x;
}

void test_make_ascii_lower_case() safe {
  CHECK(made_lower(one(U'A')) == one(U'a'));
  CHECK(made_lower(one(U'À')) == one(U'À'));
  CHECK(made_lower(one(U'a')) == one(U'a'));
  CHECK(made_lower(one(U'!')) == one(U'!'));
  // Dotted capital I, Kelvin sign, Sharp S.
  CHECK(made_lower(std2::string("H\u0130\u212a\u00df")) == sv("h\u0130\u212a\u00df"));
}

void test_make_ascii_upper_case() safe {
  CHECK(made_upper(one(U'a')) == one(U'A'));
  CHECK(made_upper(one(U'à')) == one(U'à'));
  CHECK(made_upper(one(U'A')) == one(U'A'));
  CHECK(made_upper(one(U'!')) == one(U'!'));
  CHECK(made_upper(std2::string("hıKß")) == sv("HıKß"));
}

// library/coretests/tests/char.rs

void check_encode(char32_t input, const std2::vector<char>^ expect) safe {
  std2::string s = one(input);
  CHECK(std2::checked_string_view(s.slice()).is_some());
  CHECK_EQ(s.size(), expect.size());
  for (std::size_t i = 0; i < s.size(); ++i)
    CHECK_EQ(s.slice()[i], expect[i]);
}

void test_encode_utf8() safe {
  unsafe {
    check_encode(U'x', b("\x78"));
    check_encode(U'é', b("\xc3\xa9"));
    check_encode(U'ꙮ', b("\xea\x99\xae"));
    check_encode(U'\U0001f4a9', b("\xf0\x9f\x92\xa9"));
  }
}

int main() safe {
  test_from_utf8();
  test_push_str();
  test_add_assign();
  test_push();
  test_pop();
  test_split_off_empty();
  test_split_off_ascii();
  test_split_off_unicode();
  test_str_truncate();
  test_str_clear();
  test_str_add();
  remove();
  insert();
  test_slicing();
  test_simple_types();
  test_drain();
  test_replace_range();
  test_replace_range_inclusive_range();
  test_replace_range_empty();
  test_replace_range_unbounded();
  test_extend_ref();
  test_reserve_exact();
  test_from_char();
  test_str_concat();
  test_to_ascii_uppercase();
  test_to_ascii_lowercase();
  test_make_ascii_lower_case();
  test_make_ascii_upper_case();
  test_encode_utf8();
  return 0;
}
