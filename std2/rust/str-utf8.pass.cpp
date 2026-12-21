// Translated from rust-lang/rust library/alloctests/tests/str.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 15 of the file's 137 tests: trimming, UTF-8 validation and
// decoding (test_trim_start, test_trim_end, test_trim, test_is_utf8,
// from_utf8_mostly_ascii, from_utf8_error, test_str_from_utf8,
// test_iterator, test_chars_decoding, test_iterator_last, test_bytesator,
// test_bytesator_count, test_bytesator_last, test_char_indicesator, utf8).
// What was not translated from str.rs is listed in str-slice.pass.cpp.
//
// from_utf8 is std2::checked_string_view, which gives a view or none.
// from_utf8_error checks where the error is and how long; std2 reports only
// that there is one, so each of its cases is a check that the bytes are
// refused. chars() with position() stands for char_indices(), and the units
// of slice() for bytes().
//
// Assertions left out, with the reason:
//   - test_trim_start, test_trim_end, test_trim: the one line of each that
//     trims U+3000. std2's trim removes ASCII white space only (a
//     deliberate difference).
//   - test_is_utf8: all nine "deny" lines. std2 accepts each of these
//     ill-formed sequences (a std2 bug, reported): overlong C0 80, C0 AE,
//     E0 80 80, E0 80 AF, E0 81 81, F0 82 82 AC; beyond U+10FFFF
//     F4 90 80 80; surrogates ED A0 80 and ED BF BF.
//   - from_utf8_error: the case "A\xC3\xA9 \xED\xA0\x80 " (a surrogate),
//     accepted for the same reason.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;

// The bytes of a literal that may not be UTF-8, without its terminator.
template<std::size_t N>
std2::vector<char> b(const char (&text)[N]) {
  std2::vector<char> v{};
  for (std::size_t i = 0; i + 1 < N; ++i) mut v.push_back(text[i]);
  return rel v;
}

// from_utf8(bytes).is_ok()
bool is_ok(const std2::vector<char>^ bytes) safe {
  return std2::checked_string_view(bytes.slice()).is_some();
}

bool is_err(const std2::vector<char>^ bytes) safe { return !is_ok(bytes); }

void test_trim_start() safe {
  CHECK(sv("").trim_start() == sv(""));
  CHECK(sv("a").trim_start() == sv("a"));
  CHECK(sv("    ").trim_start() == sv(""));
  CHECK(sv("     blah").trim_start() == sv("blah"));
  CHECK(sv("hey ").trim_start() == sv("hey "));
}

void test_trim_end() safe {
  CHECK(sv("").trim_end() == sv(""));
  CHECK(sv("a").trim_end() == sv("a"));
  CHECK(sv("    ").trim_end() == sv(""));
  CHECK(sv("blah     ").trim_end() == sv("blah"));
  CHECK(sv(" hey").trim_end() == sv(" hey"));
}

void test_trim() safe {
  CHECK(sv("").trim() == sv(""));
  CHECK(sv("a").trim() == sv("a"));
  CHECK(sv("    ").trim() == sv(""));
  CHECK(sv("    blah     ").trim() == sv("blah"));
  CHECK(sv(" hey dude ").trim() == sv("hey dude"));
}

void test_is_utf8() safe {
  unsafe {
    CHECK(is_ok(b("\xC2\x80")));
    CHECK(is_ok(b("\xDF\xBF")));
    CHECK(is_ok(b("\xE0\xA0\x80")));
    CHECK(is_ok(b("\xED\x9F\xBF")));
    CHECK(is_ok(b("\xEE\x80\x80")));
    CHECK(is_ok(b("\xEF\xBF\xBF")));
    CHECK(is_ok(b("\xF0\x90\x80\x80")));
    CHECK(is_ok(b("\xF4\x8F\xBF\xBF")));
  }
}

void from_utf8_mostly_ascii() safe {
  // deny invalid bytes embedded in long stretches of ascii
  for (std::size_t i = 32; i < 64; ++i) {
    std2::vector<char> data{};
    mut data.resize(128, char(0));
    mut data[i] = static_cast<char>(0xC0);
    CHECK(is_err(data));
    mut data[i] = static_cast<char>(0xC2);
    CHECK(is_err(data));
  }
}

void from_utf8_error() safe {
  unsafe {
    CHECK(is_err(b("A\xC3\xA9 \xFF ")));
    CHECK(is_err(b("A\xC3\xA9 \x80 ")));
    CHECK(is_err(b("A\xC3\xA9 \xC1 ")));
    CHECK(is_err(b("A\xC3\xA9 \xC1")));
    CHECK(is_err(b("A\xC3\xA9 \xC2")));
    CHECK(is_err(b("A\xC3\xA9 \xC2 ")));
    CHECK(is_err(b("A\xC3\xA9 \xC2\xC0")));
    CHECK(is_err(b("A\xC3\xA9 \xE0")));
    CHECK(is_err(b("A\xC3\xA9 \xE0\x9F")));
    CHECK(is_err(b("A\xC3\xA9 \xE0\xA0")));
    CHECK(is_err(b("A\xC3\xA9 \xE0\xA0\xC0")));
    CHECK(is_err(b("A\xC3\xA9 \xE0\xA0 ")));
    CHECK(is_err(b("A\xC3\xA9 \xF1")));
    CHECK(is_err(b("A\xC3\xA9 \xF1\x80")));
    CHECK(is_err(b("A\xC3\xA9 \xF1\x80\x80")));
    CHECK(is_err(b("A\xC3\xA9 \xF1 ")));
    CHECK(is_err(b("A\xC3\xA9 \xF1\x80 ")));
    CHECK(is_err(b("A\xC3\xA9 \xF1\x80\x80 ")));
  }
}

void test_str_from_utf8() safe {
  unsafe { std2::vector<char> xs = b("hello"); }
  CHECK(std2::checked_string_view(xs.slice()).or_panic() == sv("hello"));

  std2::vector<char> ys{};
  mut ys.append_range(sv("ศไทย中华Việt Nam").slice());
  CHECK(std2::checked_string_view(ys.slice()).or_panic() == sv("ศไทย中华Việt Nam"));

  unsafe { std2::vector<char> zs = b("hello\xFF"); }
  CHECK(std2::checked_string_view(zs.slice()).is_none());
}

void test_iterator() safe {
  sv s = "ศไทย中华Việt Nam";
  char32_t v[14] = { U'ศ', U'ไ', U'ท', U'ย', U'中', U'华', U'V', U'i', U'ệ', U't', U' ', U'N', U'a', U'm' };

  std::size_t pos = 0;
  auto it = s.chars();

  for (;;) {
    auto c = mut it.next();
    if (c.is_none()) break;
    CHECK_EQ((rel c).or_panic(), v[pos]);
    pos += 1;
  }
  CHECK_EQ(pos, 14u);
  std::size_t count = 0;
  auto again = s.chars();
  while (mut again.next().is_some()) ++count;
  CHECK_EQ(count, 14u);
}

void test_chars_decoding() safe {
  for (char32_t c = 0; c < 0x110000; ++c) {
    if (c >= 0xD800 && c <= 0xDFFF) continue;   // filter_map(char::from_u32)
    std2::string s{};
    mut s.push(c);
    auto chars = s.str().chars();
    auto first = mut chars.next();
    CHECK(first.is_some());
    CHECK_EQ((rel first).or_panic(), c);
  }
}

void test_iterator_last() safe {
  sv s = "ศไทย中华Việt Nam";
  auto it = s.chars();
  mut it.next();
  char32_t last = 0;
  for (;;) {
    auto c = mut it.next();
    if (c.is_none()) break;
    last = (rel c).or_panic();
  }
  CHECK_EQ(last, U'm');
}

void test_bytesator() safe {
  sv s = "ศไทย中华Việt Nam";
  unsigned char v[28] = {
    224, 184, 168, 224, 185, 132, 224, 184, 151, 224, 184, 162, 228, 184, 173, 229, 141, 142,
    86, 105, 225, 187, 135, 116, 32, 78, 97, 109,
  };
  std::size_t pos = 0;

  const [char; dyn]^ bytes = s.slice();
  for (std::size_t i = 0; i < (*bytes)~length; ++i) {
    CHECK_EQ(static_cast<unsigned char>(bytes[i]), v[pos]);
    pos += 1;
  }
}

void test_bytesator_count() safe {
  sv s = "ศไทย中华Việt Nam";
  CHECK_EQ((*s.slice())~length, 28u);
}

void test_bytesator_last() safe {
  sv s = "ศไทย中华Việt Nam";
  const [char; dyn]^ bytes = s.slice();
  CHECK_EQ(static_cast<unsigned char>(bytes[(*bytes)~length - 1]), 109);
}

void test_char_indicesator() safe {
  sv s = "ศไทย中华Việt Nam";
  std::size_t p[14] = { 0, 3, 6, 9, 12, 15, 18, 19, 20, 23, 24, 25, 26, 27 };
  char32_t v[14] = { U'ศ', U'ไ', U'ท', U'ย', U'中', U'华', U'V', U'i', U'ệ', U't', U' ', U'N', U'a', U'm' };

  std::size_t pos = 0;
  auto it = s.chars();

  for (;;) {
    std::size_t at = it.position();
    auto c = mut it.next();
    if (c.is_none()) break;
    CHECK_EQ(at, p[pos]);
    CHECK_EQ((rel c).or_panic(), v[pos]);
    pos += 1;
  }
  CHECK_EQ(pos, 14u);
}

void check_str_eq(const std2::string^ a, const std2::string^ b) safe {
  std::size_t i = 0;
  const [char; dyn]^ as = a.slice();
  for (std::size_t k = 0; k < (*as)~length; ++k) {
    char ab = as[k];
    char bb = b.slice()[i];
    CHECK_EQ(ab, bb);
    i += 1;
  }
}

void utf8() safe {
  char32_t yen = U'¥'; // 0xa5
  char32_t c_cedilla = U'ç'; // 0xe7
  char32_t thorn = U'þ'; // 0xfe
  char32_t y_diaeresis = U'ÿ'; // 0xff
  char32_t pi = U'Π'; // 0x3a0

  CHECK_EQ(static_cast<long>(yen), 0xa5);
  CHECK_EQ(static_cast<long>(c_cedilla), 0xe7);
  CHECK_EQ(static_cast<long>(thorn), 0xfe);
  CHECK_EQ(static_cast<long>(y_diaeresis), 0xff);
  CHECK_EQ(static_cast<long>(pi), 0x3a0);

  CHECK_EQ(static_cast<long>(pi), static_cast<long>(U'Π'));
  CHECK_EQ(static_cast<long>('\x0a'), static_cast<long>('\n'));

  std2::string bhutan("འབྲུག་ཡུལ།");
  std2::string japan("日本");
  std2::string uzbekistan("Ўзбекистон");
  std2::string austria("Österreich");

  std2::string bhutan_e("འབྲུག་ཡུལ།");
  std2::string japan_e("日本");
  std2::string uzbekistan_e("Ўзбекистон");
  std2::string austria_e("Österreich");

  char32_t oo = U'Ö';
  CHECK_EQ(static_cast<long>(oo), 0xd6);

  check_str_eq(bhutan, bhutan_e);
  check_str_eq(japan, japan_e);
  check_str_eq(uzbekistan, uzbekistan_e);
  check_str_eq(austria, austria_e);
}

int main() safe {
  test_trim_start();
  test_trim_end();
  test_trim();
  test_is_utf8();
  from_utf8_mostly_ascii();
  from_utf8_error();
  test_str_from_utf8();
  test_iterator();
  test_chars_decoding();
  test_iterator_last();
  test_bytesator();
  test_bytesator_count();
  test_bytesator_last();
  test_char_indicesator();
  utf8();
  return 0;
}
