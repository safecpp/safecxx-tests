// The examples of spec/std2-guide/string.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: basic_string
void construct() safe {
  string empty;
  string s("text");
  string_view view = "a view";
  string from_view(view);
  vector<char> bytes = {'o', 'k'};
  string from_bytes(bytes.slice());
  string copy = cpy s;
  mut copy.append("!");
  assert(empty.empty() && from_view == "a view" && from_bytes == "ok");
  assert(s == "text" && copy == "text!");
}

// example: str
void str_view() safe {
  string s("one two");
  string_view v = s.str();
  assert(v.split_once(" ").or_panic().second == "two");
}

// example: operator basic_string_view setup
std::size_t count_spaces(string_view text) safe {
  std::size_t n = 0;
  for (char c : *text.slice())
    if (c == ' ') ++n;
  return n;
}

// example: operator basic_string_view
void to_view() safe {
  string s("a b c");
  assert(count_spaces(s) == 2);
}

// example: slice
void slice() safe {
  string s("abc");
  assert(s.slice()[1] == 'b');
}

// example: data
void data() safe {
  string s("abc");
  const char* p = s.data();
  unsafe { assert(p[2] == 'c'); }  // p[3] is out of bounds
}

// example: size
void size() safe {
  assert(string("abc").size() == 3);
  assert(string("é").size() == 2);  // one character, two bytes
}

// example: capacity
void capacity() safe {
  string s;
  assert(s.capacity() == 0);
  mut s.append("abc");
  assert(s.capacity() >= 3);
}

// example: empty
void empty() safe {
  string s;
  assert(s.empty());
  mut s.append("a");
  assert(!s.empty());
}

// example: operator==
void equal_strings() safe {
  string a("abc");
  string b("abc");
  assert(a == b);
  assert(a == "abc");
  assert(a != "abd");
}

// example: operator<
void less_than() safe {
  string a("apple");
  string b("pear");
  assert(a < b && b >= a);
}

// example: compare
void compare_strings() safe {
  string a("a");
  string b("b");
  assert(a.compare(b) < 0);
  assert(a.compare(a) == 0);
  assert(b.compare(a) > 0);
}

// example: npos
void npos() safe {
  string s("abc");
  assert(s.find("x") == string::npos);
}

// example: find
void find_text() safe {
  string s("one two one");
  assert(s.find("one") == 0);
  assert(s.find("one", 1) == 8);
  assert(s.find('t') == 4);
}

// example: rfind
void rfind() safe {
  string s("one two one");
  assert(s.rfind("one") == 8);
}

// example: contains
void contains_text() safe {
  string s("one two");
  assert(s.contains("two"));
  assert(!s.contains("three"));
}

// example: starts_with
void starts_with_text() safe {
  string s("https://example.com");
  assert(s.starts_with("https://"));
}

// example: ends_with
void ends_with_text() safe {
  string s("notes.txt");
  assert(s.ends_with(".txt"));
}

// example: find_first_of
void find_first_of() safe {
  string s("a+b-c");
  assert(s.find_first_of("+-") == 1);
  assert(s.find_first_of("+-", 2) == 3);
}

// example: find_last_of
void find_last_of() safe {
  string s("a+b-c");
  assert(s.find_last_of("+-") == 3);
}

// example: find_first_not_of
void find_first_not_of() safe {
  string s("007");
  assert(s.find_first_not_of("0") == 2);
}

// example: find_last_not_of
void find_last_not_of() safe {
  string s("1.500");
  assert(s.find_last_not_of("0") == 2);
}

// example: is_ascii
void is_ascii() safe {
  assert(string("cafe").is_ascii());
  assert(!string("café").is_ascii());
}

// example: substr
void substr() safe {
  string s("one two");
  assert(s.substr(4) == "two");
  assert(s.substr(0, 3) == "one");
}

// example: checked_substr
void checked_substr() safe {
  string s("one two");
  assert(s.checked_substr(4).or_panic() == "two");
  assert(s.checked_substr(8).is_none());  // past the end
}

// example: trim
void trim() safe {
  string s("  a b \n");
  assert(s.trim() == "a b");
}

// example: trim_start
void trim_start() safe {
  string s("  a ");
  assert(s.trim_start() == "a ");
}

// example: trim_end
void trim_end() safe {
  string s(" a  ");
  assert(s.trim_end() == " a");
}

// example: append
void append() safe {
  string s("one");
  mut s.append(" two");
  string more(" three");
  mut s.append(more);
  assert(s == "one two three");
}

// example: operator+=
void plus_assign() safe {
  string s("one");
  mut s += " two";
  assert(s == "one two");
}

// example: push
void push() safe {
  string s("caf");
  mut s.push(U'é');
  assert(s == "café" && s.size() == 5);
}

// example: push_back
void push_back() safe {
  string s;
  for (char c = 'a'; c <= 'c'; ++c)
    mut s.push_back(c);
  assert(s == "abc");
}

// example: insert
void insert() safe {
  string s("hello world");
  mut s.insert(5, ",");
  assert(s == "hello, world");
}

// example: assign
void assign() safe {
  string s("a long text");
  mut s.assign("short");
  assert(s == "short" && s.capacity() >= 11);
}

// example: operator=
void assign_operator() safe {
  string s("old");
  mut s = "new";
  assert(s == "new");
}

// example: replace
void replace_text() safe {
  string s("hello world");
  mut s.replace(0, 5, "goodbye");
  assert(s == "goodbye world");
}

// example: erase
void erase() safe {
  string s("hello, world");
  mut s.erase(5, 1);
  assert(s == "hello world");
  mut s.erase(5);
  assert(s == "hello");
}

// example: pop_back
void pop_back() safe {
  string s("café");
  assert((mut s.pop_back()).or_panic() == U'é');
  assert(s == "caf");
}

// example: resize
void resize() safe {
  string s("abc");
  mut s.resize(5, '.');
  assert(s == "abc..");
  mut s.resize(1);
  assert(s == "a");
}

// example: clear
void clear() safe {
  string s("text");
  mut s.clear();
  assert(s.empty() && s.capacity() >= 4);
}

// example: reserve
void reserve() safe {
  string s;
  mut s.reserve(100);
  assert(s.empty() && s.capacity() >= 100);
}

// example: try_reserve
void try_reserve() safe {
  string s;
  assert(!mut s.try_reserve(std::size_t(-1)));  // no such memory
  assert(mut s.try_reserve(100));
  assert(s.empty() && s.capacity() >= 100);
}

// example: try_append
void try_append() safe {
  string s("ab");
  if (mut s.try_append("cd"))
    assert(s == "abcd");
  else
    assert(s == "ab");  // no memory: unchanged
}

// example: try_insert
void try_insert() safe {
  string s("ad");
  assert(!mut s.try_insert(3, "x"));  // past the end
  assert(mut s.try_insert(1, "bc"));
  assert(mut s.try_push(U'é') && mut s.try_push_back('!'));
  assert(!mut s.try_push(0xD800));    // not a character
  assert(s == "abcdé!");
  assert(!mut s.try_resize(5));       // would split é
  assert(mut s.try_resize(4) && s == "abcd");
}

// example: try_assign
void try_assign() safe {
  string s("one two");
  assert(!mut s.try_replace(9, 1, "x"));  // past the end
  assert(mut s.try_replace(0, 3, "1") && s == "1 two");
  if (mut s.try_assign("three"))
    assert(s == "three");
  else
    assert(s == "1 two");  // no memory: unchanged
  if (mut s.try_shrink_to_fit()) assert(s.capacity() == s.size());
}

// example: try_to_upper
void try_to_upper() safe {
  string s("Mixed");
  assert(s.try_to_upper().or_panic() == "MIXED");
  assert(s.try_to_lower().or_panic() == "mixed");
}

// example: try_clone
void try_clone() safe {
  string s("text");
  match (s.try_clone()) {
    .some(copy) => assert(copy == s);
    .none       => assert(s == "text");  // no memory: s is untouched
  };
}

// example: shrink_to_fit
void shrink_to_fit() safe {
  string s("text");
  mut s.reserve(100);
  mut s.shrink_to_fit();
  assert(s.capacity() == 4);
}

// example: operator+
void plus() safe {
  string s("one");
  string longer = s + " two";
  assert(longer == "one two" && s == "one");
}

// example: to_upper
void to_upper() safe {
  string s("café 1");
  assert(s.to_upper() == "CAFé 1");
}

// example: to_lower
void to_lower() safe {
  string s("Hello");
  assert(s.to_lower() == "hello");
}

// example: replace_all
void replace_all() safe {
  string s("a.b.c");
  assert(s.replace_all(".", "::") == "a::b::c");
}

// example: to_string
void number_to_string() safe {
  assert(to_string(-42) == "-42");
  assert(to_string(0.1) == "0.1");
  assert(to_string(2.0) == "2");
  assert(to_string(true) == "true");
}

// example: try_to_string
void number_try_to_string() safe {
  match (try_to_string(-42)) {
    .some(text) => assert(text == "-42");
    .none       => assert(true);  // no memory
  };
  assert(try_to_string(0.1).or_panic() == "0.1");
  assert(try_to_string(true).or_panic() == "true");
}

// example: parse
void parse_number() safe {
  assert(parse<int>("-42").or_panic() == -42);
  assert(parse<double>("2.5").or_panic() == 2.5);
  assert(parse<int>("ff", 16).or_panic() == 255);
}

// example: parse_error
void why_parse_failed() safe {
  assert(parse<int>("").err_or_panic() == parse_error::empty);
  assert(parse<int>("12 apples").err_or_panic() == parse_error::invalid);
  assert(parse<unsigned char>("256").err_or_panic() == parse_error::overflow);
}

// example: is_ascii_digit
void digit() safe {
  assert(is_ascii_digit('7'));
  assert(!is_ascii_digit('a'));
}

// example: is_ascii_hexdigit
void hexdigit() safe {
  assert(is_ascii_hexdigit('F'));
  assert(!is_ascii_hexdigit('g'));
}

// example: is_ascii_alphabetic
void alphabetic() safe {
  assert(is_ascii_alphabetic('q'));
  assert(!is_ascii_alphabetic(U'é'));  // a letter, but not in ASCII
}

// example: is_ascii_alphanumeric
void alphanumeric() safe {
  assert(is_ascii_alphanumeric('q') && is_ascii_alphanumeric('7'));
  assert(!is_ascii_alphanumeric('_'));
}

// example: is_ascii_uppercase
void uppercase() safe {
  assert(is_ascii_uppercase('Q'));
  assert(!is_ascii_uppercase('q'));
}

// example: is_ascii_lowercase
void lowercase() safe {
  assert(is_ascii_lowercase('q'));
  assert(!is_ascii_lowercase('Q'));
}

// example: is_ascii_punctuation
void punctuation() safe {
  assert(is_ascii_punctuation('_') && is_ascii_punctuation('!'));
  assert(!is_ascii_punctuation(' '));
}

// example: is_ascii_whitespace
void whitespace() safe {
  assert(is_ascii_whitespace(' ') && is_ascii_whitespace('\n'));
  assert(!is_ascii_whitespace('x'));
}

// example: to_ascii_uppercase
void upper_letter() safe {
  assert(to_ascii_uppercase('a') == 'A');
  assert(to_ascii_uppercase('1') == '1');
}

// example: to_ascii_lowercase
void lower_letter() safe {
  assert(to_ascii_lowercase('A') == 'a');
}

// example: to_digit
void digit_value() safe {
  assert(to_digit('7').or_panic() == 7);
  assert(to_digit('f', 16).or_panic() == 15);
  assert(to_digit('8', 8).is_none());
}

// example: checked_string_view
void checked_view() safe {
  vector<char> bytes = {'o', 'k'};
  assert(checked_string_view(bytes.slice()).or_panic() == "ok");
  mut bytes.push_back(char(0xff));  // never part of UTF-8
  assert(checked_string_view(bytes.slice()).is_none());
}

// example: string_from_utf8_lossy
void lossy() safe {
  vector<char> bytes = {'a', char(0xff), 'b'};
  assert(string_from_utf8_lossy(bytes.slice()) == "a\uFFFDb");
}

// example: operator""sv2
void view_literal() safe {
  auto v = "text"sv2;  // a string_view, not a const char*
  assert(v.size() == 4);
}

// example: operator""s2
void string_literal() safe {
  auto s = "text"s2;  // a string
  mut s.append("!");
  assert(s == "text!");
}

// example: interfaces
void string_interfaces() safe {
  string a("a");
  string b("b");
  assert(compare(^const a, ^const b) == ordering::less);
  assert(display_string(^const a) == "a");
  string_view view = "text";
  string s = into<string>(view);
  assert(s == "text");
  hash<string> of_string;
  hash<string_view> of_view;
  assert(of_string(^const s) == of_view(^const view));
}
// end

int main() {
  construct(); str_view(); to_view(); slice(); data(); size(); capacity();
  empty(); equal_strings(); less_than(); compare_strings(); npos(); find_text();
  rfind(); contains_text(); starts_with_text(); ends_with_text();
  find_first_of(); find_last_of(); find_first_not_of(); find_last_not_of();
  try_reserve(); try_append(); try_insert(); try_clone(); number_try_to_string();
  try_assign(); try_to_upper();
  is_ascii(); substr(); checked_substr(); trim(); trim_start(); trim_end(); append();
  plus_assign(); push(); push_back(); insert(); assign(); assign_operator();
  replace_text(); erase(); pop_back(); resize(); clear(); reserve();
  shrink_to_fit(); plus(); to_upper(); to_lower(); replace_all();
  number_to_string(); parse_number(); why_parse_failed(); digit(); hexdigit();
  alphabetic(); alphanumeric(); uppercase(); lowercase(); punctuation();
  whitespace(); upper_letter(); lower_letter(); digit_value(); checked_view();
  lossy(); view_literal(); string_literal(); string_interfaces();
}
