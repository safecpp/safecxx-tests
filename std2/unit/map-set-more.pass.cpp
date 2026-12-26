// Lookup by a string_view or a literal in a map or set of strings, for_each,
// values and retain on the maps, lower_bound and the set operations.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/ordered.h"

#feature on safety

using unit::counted;
using std2::string;
using std2::string_view;

template<class M>
void lookups() safe {
  M m{};
  mut m.insert(string("one"), 1);
  mut m.insert(string("two"), 2);
  mut m.insert(string("a key too long to be stored in place"), 3);
  string_view view = "one";
  string owned("two");
  CHECK_EQ(*m.get("one").or_panic(), 1);
  CHECK_EQ(*m.get(view).or_panic(), 1);
  CHECK_EQ(*m.get(owned).or_panic(), 2);
  CHECK_EQ(*m.get(owned.str()).or_panic(), 2);
  CHECK(m.get("on").is_none());
  CHECK(m.get("").is_none());
  CHECK_EQ(m["a key too long to be stored in place"], 3);
  CHECK(m.contains_key("two"));
  CHECK(!m.contains_key("three"));
  *(mut m.get_mut("two")).or_panic() = 20;
  CHECK_EQ(m[owned], 20);
  CHECK((mut m.get_mut("three")).is_none());
  CHECK_EQ((mut m.remove("two")).or_panic(), 20);
  CHECK((mut m.remove("two")).is_none());
  CHECK_EQ(m.size(), 2u);
}

template<class M>
void change_values() safe {
  M m{};
  for (int i = 0; i < 100; ++i) mut m.insert(i, i);
  mut m.for_each([](const int^ k, int^ v) safe { *v = *k * 2; });
  int sum = 0;
  for (const int^ v : m.values()) sum += *v;
  CHECK_EQ(sum, 9900);
  int calls = 0;
  mut m.retain([c = ^calls](const int^ k, int^ v) mutable safe { ++*c; ++*v; return *k % 3 == 0; });
  CHECK_EQ(calls, 100);
  CHECK_EQ(m.size(), 34u);
  CHECK_EQ(m[99], 199);
  CHECK(m.get(98).is_none());
  mut m.insert(98, 5);
  CHECK_EQ(m.size(), 35u);
  mut m.retain([](const int^, int^) safe { return false; });
  CHECK(m.empty());
  mut m.for_each([](const int^, int^) safe { CHECK(false); });
}

// Each value that isn't kept is dropped once.
template<class M>
void retain_drops() safe {
  int live = unit::live();
  {
    M m{};
    for (int i = 0; i < 20; ++i) mut m.insert(i, counted(i));
    mut m.retain([](const int^ k, counted^ v) safe { return *k < 5; });
    CHECK_EQ(unit::live(), live + 5);
  }
  CHECK_EQ(unit::live(), live);
}

template<class S>
S of(std2::vector<int> values) safe {
  S s{};
  for (int v : rel values) mut s.insert(v);
  return rel s;
}

template<class S>
void set_operations() safe {
  S a = of<S>({1, 2, 3, 4});
  S b = of<S>({3, 4, 5});
  S none{};
  auto check = [](const S^ s, std2::vector<int> want) safe {
    std::size_t n = 0;
    for (int v : rel want) { CHECK(s.contains(v)); ++n; }
    CHECK_EQ(s.size(), n);
  };
  check(std2::set_union(a, b), {1, 2, 3, 4, 5});
  check(std2::set_intersection(a, b), {3, 4});
  check(std2::set_difference(a, b), {1, 2});
  check(std2::set_symmetric_difference(a, b), {1, 2, 5});
  check(std2::set_union(a, none), {1, 2, 3, 4});
  check(std2::set_intersection(none, a), std2::vector<int>{});
  CHECK(!a.is_subset(b));
  CHECK(std2::set_intersection(a, b).is_subset(a));
  CHECK(a.is_superset(none));
  CHECK(none.is_subset(none));
  CHECK(!a.is_disjoint(b));
  CHECK(std2::set_difference(a, b).is_disjoint(b));
  mut a.retain([](const int^ k) safe { return *k > 2; });
  check(a, {3, 4});
}

template<class S>
void string_sets() safe {
  S s{};
  mut s.insert(string("x"));
  mut s.insert(string("y"));
  CHECK(s.contains("x"));
  CHECK(!s.contains("z"));
  CHECK(mut s.remove("x"));
  CHECK(!mut s.remove("x"));
  CHECK_EQ(s.size(), 1u);
}

void bounds() safe {
  std2::set<int> s = of<std2::set<int>>({10, 20, 30});
  CHECK_EQ(unit::lower(s, 20), 1u);
  CHECK_EQ(unit::upper(s, 20), 2u);
  CHECK_EQ(unit::lower(s, 21), 2u);
  CHECK_EQ(unit::lower(s, 31), 3u);
  CHECK_EQ(unit::upper(s, 0), 0u);
  std2::set<string> t{};
  mut t.insert(string("b"));
  mut t.insert(string("d"));
  CHECK_EQ(t.size() - unit::left(t.lower_bound("c")), 1u);
  CHECK_EQ(t.size() - unit::left(t.upper_bound("d")), 2u);
  std2::map<string, int> m{};
  mut m.insert(string("b"), 1);
  mut m.insert(string("d"), 2);
  CHECK_EQ(m.size() - unit::left(m.lower_bound("b")), 0u);
  CHECK_EQ(m.size() - unit::left(m.upper_bound("b")), 1u);
}

// A key type of the program's own that can be looked up by its number.
struct user {
  int id;
  string name;
  bool operator<(self const^, const user^ rhs) safe { return self->id < rhs->id; }
  bool operator==(self const^, const user^ rhs) safe { return self->id == rhs->id; }
};
template<> struct std2::key_view<user> {
  using type = int;
  static int of(const user^ u) noexcept safe { return u->id; }
};
template<> struct std2::hash<user> {
  std::size_t operator()(self, const user^ u) safe { return std2::hash<int>()(u->id); }
};
void own_key() safe {
  std2::map<user, int> m{};
  mut m.insert(user{7, string("seven")}, 70);
  CHECK_EQ(m[7], 70);
  CHECK(m.get(8).is_none());
  std2::unordered_map<user, int> u{};
  mut u.insert(user{7, string("seven")}, 70);
  CHECK_EQ(u[7], 70);
}

int main() safe {
  lookups<std2::map<string, int>>();
  lookups<std2::unordered_map<string, int>>();
  change_values<std2::map<int, int>>();
  change_values<std2::unordered_map<int, int>>();
  retain_drops<std2::map<int, counted>>();
  retain_drops<std2::unordered_map<int, counted>>();
  set_operations<std2::set<int>>();
  set_operations<std2::unordered_set<int>>();
  string_sets<std2::set<string>>();
  string_sets<std2::unordered_set<string>>();
  bounds();
  own_key();
  return 0;
}
