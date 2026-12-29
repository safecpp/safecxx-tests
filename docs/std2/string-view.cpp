// The examples of spec/std2-guide/string-view.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: basic_string_view
void construct() safe {
  string_view literal = "hello";
  vector<char> bytes = {'o', 'k'};
  string_view v(bytes.slice());  // checks that the bytes are UTF-8
  assert(literal.size() == 5 && v == "ok");
}

// example: basic_string_view unchecked
void construct_unchecked() safe {
  vector<char> bytes = {'o', 'k'};
  // Letters of ASCII are well-formed UTF-8.
  unsafe { string_view v(bytes.slice(), string_view::no_utf_check{}); }
  assert(v == "ok");
}

// example: is_valid_utf
void is_valid_utf() safe {
  vector<char> bytes = {'o', 'k'};
  assert(string_view::is_valid_utf(bytes.slice()));
  mut bytes.push_back(char(0xff));  // never part of UTF-8
  assert(!string_view::is_valid_utf(bytes.slice()));
}

// example: size
void size() safe {
  assert(string_view("abc").size() == 3);
  assert(string_view("é").size() == 2);  // one character, two bytes
}

// example: empty
void empty() safe {
  assert(string_view("").empty());
  assert(!string_view("a").empty());
}

// example: slice
void slice() safe {
  string_view v = "abc";
  assert(v.slice()[1] == 'b');
}

// example: data
void data() safe {
  string_view v = "abc";
  const char* p = v.data();
  unsafe { assert(p[2] == 'c'); }
}

// example: is_char_boundary
void is_char_boundary() safe {
  string_view v = "aéb";
  assert(v.is_char_boundary(1));   // é starts here
  assert(!v.is_char_boundary(2));  // the second byte of é
  assert(v.is_char_boundary(3));
}

// example: is_ascii
void is_ascii() safe {
  assert(string_view("cafe").is_ascii());
  assert(!string_view("café").is_ascii());
}

// example: operator==
void equal_views() safe {
  string_view v = "abc";
  assert(v == "abc");
  assert(v != "abd");
}

// example: operator<
void less_than() safe {
  string_view a = "apple";
  string_view b = "pear";
  assert(a < b && b >= a);
  assert(string_view("Z") < string_view("a"));  // capitals come first in ASCII
}

// example: compare
void compare_views() safe {
  string_view v = "b";
  assert(v.compare("a") > 0);
  assert(v.compare("b") == 0);
  assert(v.compare("c") < 0);
}

// example: npos
void npos() safe {
  string_view v = "abc";
  assert(v.find("x") == string_view::npos);
  assert(v.substr(1, string_view::npos) == "bc");
}

// example: find
void find_text() safe {
  string_view v = "one two one";
  assert(v.find("one") == 0);
  assert(v.find("one", 1) == 8);
  assert(v.find('t') == 4);
  assert(v.find("three") == string_view::npos);
}

// example: rfind
void rfind() safe {
  string_view v = "one two one";
  assert(v.rfind("one") == 8);
}

// example: contains
void contains_text() safe {
  string_view v = "one two";
  assert(v.contains("two"));
  assert(!v.contains("three"));
}

// example: starts_with
void starts_with_text() safe {
  string_view v = "https://example.com";
  assert(v.starts_with("https://"));
}

// example: ends_with
void ends_with_text() safe {
  string_view v = "notes.txt";
  assert(v.ends_with(".txt"));
}

// example: find_first_of
void find_first_of() safe {
  string_view v = "a+b-c";
  assert(v.find_first_of("+-") == 1);
  assert(v.find_first_of("+-", 2) == 3);
}

// example: find_last_of
void find_last_of() safe {
  string_view v = "dir/sub\\file";
  assert(v.find_last_of("/\\") == 7);
}

// example: find_first_not_of
void find_first_not_of() safe {
  string_view v = "007";
  assert(v.find_first_not_of("0") == 2);
}

// example: find_last_not_of
void find_last_not_of() safe {
  string_view v = "1.500";
  assert(v.find_last_not_of("0") == 2);
}

// example: substr
void substr() safe {
  string_view v = "one two";
  assert(v.substr(4) == "two");
  assert(v.substr(0, 3) == "one");
  assert(v.substr(4, 100) == "two");  // stops at the end
}

// example: checked_substr
void checked_substr() safe {
  string_view v = "one two";
  assert(v.checked_substr(4).or_panic() == "two");
  assert(v.checked_substr(7).or_panic().empty());
  assert(v.checked_substr(8).is_none());     // past the end
  string_view accented = "é!";               // é is two code units
  assert(accented.checked_substr(1).is_none());
  assert(accented.checked_substr(2).or_panic() == "!");
}

// example: trim
void trim() safe {
  assert(string_view("  a b \n").trim() == "a b");
}

// example: trim_start
void trim_start() safe {
  assert(string_view("  a ").trim_start() == "a ");
}

// example: trim_end
void trim_end() safe {
  assert(string_view(" a  ").trim_end() == " a");
}

// example: strip_prefix
void strip_prefix() safe {
  string_view option = "--name";
  assert(option.strip_prefix("--").or_panic() == "name");
  assert(option.strip_prefix("++").is_none());
}

// example: strip_suffix
void strip_suffix() safe {
  string_view file = "notes.txt";
  assert(file.strip_suffix(".txt").or_panic() == "notes");
  assert(file.strip_suffix(".md").is_none());
}

// example: split_once
void split_once() safe {
  string_view v = "key=a=b";
  auto parts = v.split_once("=").or_panic();
  assert(parts.first == "key" && parts.second == "a=b");
  assert(v.split_once(":").is_none());
}

// example: rsplit_once
void rsplit_once() safe {
  string_view v = "archive.tar.gz";
  auto parts = v.rsplit_once(".").or_panic();
  assert(parts.first == "archive.tar" && parts.second == "gz");
}

// example: remove_prefix
void remove_prefix() safe {
  string_view v = "one two";
  mut v.remove_prefix(4);
  assert(v == "two");
}

// example: remove_suffix
void remove_suffix() safe {
  string_view v = "one two";
  mut v.remove_suffix(4);
  assert(v == "one");
}

// example: replace_all
void replace_all() safe {
  string_view v = "a.b.c";
  string s = v.replace_all(".", "::");
  assert(s == "a::b::c");
}

// example: split
void split_text() safe {
  vector<string_view> pieces;
  for (string_view piece : string_view("a,,b").split(","))
    mut pieces.push_back(piece);
  assert(pieces.size() == 3);
  assert(pieces[0] == "a" && pieces[1] == "" && pieces[2] == "b");
}

// example: split_whitespace
void split_whitespace() safe {
  vector<string_view> words;
  for (string_view word : string_view("  one\ttwo \n").split_whitespace())
    mut words.push_back(word);
  assert(words.size() == 2);
  assert(words[0] == "one" && words[1] == "two");
}

// example: lines
void lines() safe {
  int count = 0;
  for (string_view line : string_view("one\r\ntwo\n").lines()) {
    assert(line == "one" || line == "two");
    ++count;
  }
  assert(count == 2);
}

// example: chars
void chars() safe {
  int count = 0;
  for (char32_t c : string_view("aé€").chars())
    ++count;
  assert(count == 3);  // of 6 bytes
}

// example: next
void next_piece() safe {
  auto words = string_view("one two").split_whitespace();
  assert((mut words.next()).or_panic() == "one");
  assert((mut words.next()).or_panic() == "two");
  assert((mut words.next()).is_none());
}

// example: position
void char_position() safe {
  auto it = string_view("éa").chars();
  assert(it.position() == 0);
  assert((mut it.next()).or_panic() == U'é');
  assert(it.position() == 2);
}

// example: basic_string_split
void make_split() safe {
  basic_string_split<char> pieces("a-b", "-");
  assert((mut pieces.next()).or_panic() == "a");
}

// example: basic_string_words
void make_words() safe {
  basic_string_words<char> words(string_view("one two"));
  assert((mut words.next()).or_panic() == "one");
}

// example: basic_string_lines
void make_lines() safe {
  basic_string_lines<char> lines(string_view("one\ntwo"));
  assert((mut lines.next()).or_panic() == "one");
}

// example: basic_string_chars
void make_chars() safe {
  basic_string_chars<char> chars(string_view("ab"));
  assert((mut chars.next()).or_panic() == U'a');
}

// example: join
void join_texts() safe {
  vector<string> names = {string("Ada"), string("Grace")};
  assert(join(names.iter(), ", ") == "Ada, Grace");
  assert(join(string_view(" x  y ").split_whitespace(), " ") == "x y");
}
// end

int main() {
  construct(); construct_unchecked(); is_valid_utf(); size(); empty(); slice();
  data(); is_char_boundary(); is_ascii(); equal_views(); less_than();
  compare_views(); npos(); find_text(); rfind(); contains_text();
  starts_with_text(); ends_with_text(); find_first_of(); find_last_of();
  find_first_not_of(); find_last_not_of(); substr(); checked_substr(); trim(); trim_start();
  trim_end(); strip_prefix(); strip_suffix(); split_once(); rsplit_once();
  remove_prefix(); remove_suffix(); replace_all(); split_text();
  split_whitespace(); lines(); chars(); next_piece(); char_position();
  make_split(); make_words(); make_lines(); make_chars(); join_texts();
}
