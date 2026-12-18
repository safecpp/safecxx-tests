// Translated from rust-lang/rust library/alloctests/tests/str.rs at commit
// 7814736. The original is licensed under MIT or Apache-2.0; this
// translation is under the same terms.
//
// Carries 18 of the file's 137 tests: the comparisons and searches (test_le,
// test_find, test_rfind, test_find_str, test_starts_with, test_ends_with,
// test_is_empty, test_contains, test_contains_char, test_total_ord,
// test_pattern_deref_forward, strslice_issue_16589, strslice_issue_16878,
// strslice_issue_104726, test_strslice_contains, starts_with_in_unicode,
// starts_short_long, contains_weird_cases). The other tests of str.rs are in
// str-slice, str-utf8 and str-split, where the list of what was not
// translated is.
//
// Differences in spelling: a Rust find gives Some(n) or None, std2's gives n
// or npos; a Rust pattern that is a char is a one-unit find for an ASCII
// char and a text find otherwise, since std2 searches for code units. The
// assertions that pass a closure as the pattern are left out (std2 has no
// pattern API): the second and fourth of test_find and of test_rfind.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

using sv = std2::string_view;
constexpr std::size_t npos = sv::npos;

void test_le() safe {
  // a <= b is !(b < a): std2 views have < and ==.
  CHECK(!(sv("") < sv("")));
  CHECK(!(sv("foo") < sv("")));
  CHECK(!(sv("foo") < sv("foo")));
  CHECK(sv("foo") != sv("bar"));
}

void test_find() safe {
  CHECK_EQ(sv("hello").find('l'), 2u);
  CHECK_EQ(sv("hello").find('x'), npos);
  CHECK_EQ(sv("ประเทศไทย中华Việt Nam").find("华"), 30u);
}

void test_rfind() safe {
  CHECK_EQ(sv("hello").rfind("l"), 3u);
  CHECK_EQ(sv("hello").rfind("x"), npos);
  CHECK_EQ(sv("ประเทศไทย中华Việt Nam").rfind("华"), 30u);
}

void test_find_str() safe {
  // byte positions
  CHECK_EQ(sv("").find(""), 0u);
  CHECK_EQ(sv("banana").find("apple pie"), npos);

  sv data = "abcabc";
  CHECK_EQ(data.substr(0, 6).find("ab"), 0u);
  CHECK_EQ(data.substr(2, 4).find("ab"), 3u - 2u);
  CHECK_EQ(data.substr(2, 2).find("ab"), npos);

  sv string = "ประเทศไทย中华Việt Nam";
  std2::string owned(string);
  mut owned += string;
  sv all = owned.str();
  CHECK_EQ(all.find("ไท华"), npos);
  CHECK_EQ(all.substr(0, 43).find(""), 0u);
  CHECK_EQ(all.substr(6, 37).find(""), 6u - 6u);

  CHECK_EQ(all.substr(0, 43).find("ประ"), 0u);
  CHECK_EQ(all.substr(0, 43).find("ทศไ"), 12u);
  CHECK_EQ(all.substr(0, 43).find("ย中"), 24u);
  CHECK_EQ(all.substr(0, 43).find("iệt"), 34u);
  CHECK_EQ(all.substr(0, 43).find("Nam"), 40u);

  CHECK_EQ(all.substr(43, 43).find("ประ"), 43u - 43u);
  CHECK_EQ(all.substr(43, 43).find("ทศไ"), 55u - 43u);
  CHECK_EQ(all.substr(43, 43).find("ย中"), 67u - 43u);
  CHECK_EQ(all.substr(43, 43).find("iệt"), 77u - 43u);
  CHECK_EQ(all.substr(43, 43).find("Nam"), 83u - 43u);

  // find every substring -- assert that it finds it, or an earlier occurrence.
  sv text = "Việt Namacbaabcaabaaba";
  for (std::size_t i = 0; i < text.size(); ++i) {
    if (!text.is_char_boundary(i)) continue;
    std::size_t ip = i + 1;
    while (!text.is_char_boundary(ip)) ++ip;
    for (std::size_t end = ip; end <= text.size(); ++end) {
      if (!text.is_char_boundary(end)) continue;
      sv pat = text.substr(i, end - i);
      std::size_t first = text.find(pat);
      CHECK(first != npos && first <= i);
      std::size_t last = text.rfind(pat);
      CHECK(last != npos && last >= i);
    }
  }
}

void test_starts_with() safe {
  CHECK(sv("").starts_with(""));
  CHECK(sv("abc").starts_with(""));
  CHECK(sv("abc").starts_with("a"));
  CHECK(!sv("a").starts_with("abc"));
  CHECK(!sv("").starts_with("abc"));
  CHECK(!sv("ödd").starts_with("-"));
  CHECK(sv("ödd").starts_with("öd"));
}

void test_ends_with() safe {
  CHECK(sv("").ends_with(""));
  CHECK(sv("abc").ends_with(""));
  CHECK(sv("abc").ends_with("c"));
  CHECK(!sv("a").ends_with("abc"));
  CHECK(!sv("").ends_with("abc"));
  CHECK(!sv("ddö").ends_with("-"));
  CHECK(sv("ddö").ends_with("dö"));
}

void test_is_empty() safe {
  CHECK(sv("").empty());
  CHECK(!sv("a").empty());
}

void test_contains() safe {
  CHECK(sv("abcde").contains("bcd"));
  CHECK(sv("abcde").contains("abcd"));
  CHECK(sv("abcde").contains("bcde"));
  CHECK(sv("abcde").contains(""));
  CHECK(sv("").contains(""));
  CHECK(!sv("abcde").contains("def"));
  CHECK(!sv("").contains("a"));

  sv data = "ประเทศไทย中华Việt Nam";
  CHECK(data.contains("ประเ"));
  CHECK(data.contains("ะเ"));
  CHECK(data.contains("中华"));
  CHECK(!data.contains("ไท华"));
}

void test_contains_char() safe {
  CHECK(sv("abc").find('b') != npos);
  CHECK(sv("a").find('a') != npos);
  CHECK(sv("abc").find('d') == npos);
  CHECK(sv("").find('a') == npos);
}

void test_total_ord() safe {
  CHECK(sv("1234").compare("123") > 0);
  CHECK(sv("123").compare("1234") < 0);
  CHECK(sv("1234").compare("1234") == 0);
  CHECK(sv("12345555").compare("123456") < 0);
  CHECK(sv("22").compare("1234") > 0);
}

void test_pattern_deref_forward() safe {
  sv data = "aabcdaa";
  CHECK(data.contains("bcd"));
  sv needle = "bcd";
  CHECK(data.contains(needle));
  std2::string owned("bcd");
  CHECK(data.contains(owned.str()));
}

void check_contains_all_substrings(sv haystack_all) safe {
  std2::string modified_needle{};
  sv nul = sv("\0x").substr(0, 1);   // the text "\0"
  for (std::size_t i = 0; i < haystack_all.size(); ++i) {
    // check different haystack lengths since we special-case short haystacks.
    sv haystack = haystack_all.substr(0, i);
    CHECK(haystack.contains(""));
    for (std::size_t j = 0; j < haystack.size(); ++j) {
      for (std::size_t k = j + 1; k <= haystack.size(); ++k) {
        sv needle = haystack.substr(j, k - j);
        CHECK(haystack.contains(needle));
        mut modified_needle.clear();
        mut modified_needle += needle;
        mut modified_needle.replace(0, 1, nul);
        CHECK(!haystack.contains(modified_needle.str()));
        mut modified_needle.clear();
        mut modified_needle += needle;
        mut modified_needle.replace(needle.size() - 1, 1, nul);
        CHECK(!haystack.contains(modified_needle.str()));
      }
    }
  }
}

void strslice_issue_16589() safe {
  CHECK(sv("bananas").contains("nana"));

  // prior to the fix for #16589, x.contains("abcdabcd") returned false
  // test all substrings for good measure
  check_contains_all_substrings("012345678901234567890123456789bcdabcdabcd");
}

void strslice_issue_16878() safe {
  CHECK(!sv("1234567ah012345678901ah").contains("hah"));
  CHECK(!sv("00abc01234567890123456789abc").contains("bcabc"));
}

void strslice_issue_104726() safe {
  // Edge-case in the simd_contains impl.
  // The first and last byte are the same so it backtracks by one byte
  // which aligns with the end of the string. Previously incorrect offset calculations
  // lead to out-of-bounds slicing.
  sv needle =                        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaba";
  sv haystack = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab";
  CHECK(!haystack.contains(needle));
}

void test_strslice_contains() safe {
  sv x = "There are moments, Jeeves, when one asks oneself, 'Do trousers matter?'";
  check_contains_all_substrings(x);
}

void starts_with_in_unicode() safe {
  CHECK(!sv("├── Cargo.toml").starts_with("# "));
}

void starts_short_long() safe {
  CHECK(!sv("").starts_with("##"));
  CHECK(!sv("##").starts_with("####"));
  CHECK(sv("####").starts_with("##"));
  CHECK(!sv("##ä").starts_with("####"));
  CHECK(sv("####ä").starts_with("##"));
  CHECK(!sv("##").starts_with("####ä"));
  CHECK(sv("##ä##").starts_with("##ä"));

  CHECK(sv("").starts_with(""));
  CHECK(sv("ä").starts_with(""));
  CHECK(sv("#ä").starts_with(""));
  CHECK(sv("##ä").starts_with(""));
  CHECK(sv("ä###").starts_with(""));
  CHECK(sv("#ä##").starts_with(""));
  CHECK(sv("##ä#").starts_with(""));
}

void contains_weird_cases() safe {
  CHECK(sv("* \t").find(' ') != npos);
  CHECK(sv("* \t").find('?') == npos);
  CHECK(!sv("* \t").contains("\U0001F4A9"));
}

int main() safe {
  test_le();
  test_find();
  test_rfind();
  test_find_str();
  test_starts_with();
  test_ends_with();
  test_is_empty();
  test_contains();
  test_contains_char();
  test_total_ord();
  test_pattern_deref_forward();
  strslice_issue_16589();
  strslice_issue_16878();
  strslice_issue_104726();
  test_strslice_contains();
  starts_with_in_unicode();
  starts_short_long();
  contains_weird_cases();
  return 0;
}
