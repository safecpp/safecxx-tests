// Containers, optional, expected, pair, tuples and arrays implement display
// when what they hold does, so format and println take them.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using std2::string;
using std2::string_view;
struct opaque { int v; };

template<class T>
void shows(const T^ x, string_view want) safe {
  string got = std2::display_string(x);
  if (!(got.str() == want)) std2::println("got {} want {}", got, want);
  CHECK(got.str() == want);
  CHECK(std2::format("{}", *x).str() == want);
}

int main() safe {
  std2::vector<int> v { 1, 2, 3 };
  shows(v, "[1, 2, 3]");
  shows(std2::vector<int>{}, "[]");
  std2::vector<string> words{};
  mut words.push_back(string("a, b"));
  mut words.push_back(string("say \"hi\"\n\\ \x01\x1f €"));
  shows(words, "[\"a, b\", \"say \\\"hi\\\"\\n\\\\ \\u{1}\\u{1f} €\"]");
  std2::vector<char> chars { 'a', '\'', '"' };
  shows(chars, "['a', '\\'', '\"']");
  [int; 2] array { 4, 5 };
  shows(array, "[4, 5]");
  std2::deque<double> d{};
  mut d.push_back(1.5);
  mut d.push_front(-2.0);
  shows(d, "[-2, 1.5]");
  std2::set<int> s{};
  mut s.insert(2);
  mut s.insert(1);
  shows(s, "{1, 2}");
  std2::unordered_set<int> us{};
  mut us.insert(2);
  shows(us, "{2}");
  std2::map<string, std2::vector<int>> m{};
  mut m.insert(string("x"), std2::vector<int>{1});
  mut m.insert(string("y"), std2::vector<int>{});
  shows(m, "{\"x\": [1], \"y\": []}");
  std2::unordered_map<int, bool> um{};
  mut um.insert(1, true);
  shows(um, "{1: true}");
  shows(std2::pair<int, string>(1, string("a")), "(1, \"a\")");
  shows((1, string("a"), 'c'), "(1, \"a\", 'c')");
  shows((1,), "(1,)");
  shows((), "()");
  std2::optional<string> some = .some(string("a"));
  std2::optional<string> none = .none;
  shows(some, "some(\"a\")");
  shows(none, "none");
  std2::expected<int, string> ok = .ok(1);
  std2::expected<int, string> err = .err(string("bad"));
  shows(ok, "ok(1)");
  shows(err, "err(\"bad\")");
  string kept("kept");
  std2::vector<const string^> borrows{};
  mut borrows.push_back(kept);
  shows(borrows, "[\"kept\"]");
  // The specification is a string's.
  CHECK(std2::format("{:>10}|{:-<8}|", v, some).str() == string_view(" [1, 2, 3]|some(\"a\")|"));

  static_assert(!impl<std2::vector<opaque>, std2::display>);
  static_assert(!impl<(int, opaque), std2::display>);
  static_assert(!impl<std2::optional<opaque>, std2::display>);
  return 0;
}
