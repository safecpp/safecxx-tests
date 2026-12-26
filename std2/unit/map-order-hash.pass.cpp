// The order of a map or set and the hash of an unordered_map or
// unordered_set can be given: as a type, or as an object with state. The
// string_view lookups are there when the order or the hash takes the view.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/ordered.h"

#feature on safety

using std2::string;
using std2::string_view;

struct descending {
  bool operator()(const self^, const int^ a, const int^ b) safe { return *a > *b; }
};

// Every float has a place: NaNs after everything else.
struct total_float {
  bool operator()(const self^, const float^ a, const float^ b) safe {
    if (*a != *a) return false;
    if (*b != *b) return true;
    return *a < *b;
  }
};

// The order is known only at run time.
struct by_digit {
  int base;
  bool operator()(const self^, const int^ a, const int^ b) safe {
    return *a % self->base < *b % self->base;
  }
};

char lower(char c) safe { return c >= 'A' && c <= 'Z' ? (char)(c + 32) : c; }

bool less_no_case(string_view a, string_view b) safe {
  const [char; dyn]^ x = a.slice();
  const [char; dyn]^ y = b.slice();
  for (std::size_t i = 0; i < a.size() && i < b.size(); ++i)
    if (lower(x[i]) != lower(y[i])) return lower(x[i]) < lower(y[i]);
  return a.size() < b.size();
}

struct no_case {
  bool operator()(const self^, const string^ a, const string^ b) safe {
    return less_no_case(a.str(), b.str());
  }
  bool operator()(const self^, const string_view^ a, const string_view^ b) safe {
    return less_no_case(*a, *b);
  }
};

// Takes the key only, so there is no lookup by a string_view.
struct by_length {
  bool operator()(const self^, const string^ a, const string^ b) safe { return a.size() < b.size(); }
};

template<class M>
concept finds_view = requires(const M^ m, string_view v) { m.get(v); };
static_assert(finds_view<std2::map<string, int>>);
static_assert(finds_view<std2::map<string, int, no_case>>);
static_assert(!finds_view<std2::map<string, int, by_length>>);
static_assert(finds_view<std2::flat_map<string, int, no_case>>);
static_assert(!finds_view<std2::flat_map<string, int, by_length>>);

// An order without state takes no room.
static_assert(sizeof(std2::map<int, int, descending>) == sizeof(std2::map<int, int>));
static_assert(sizeof(std2::flat_map<int, int, descending>) == sizeof(std2::vector<int>));

template<template<class, class, class> class M>
void maps() safe {
  M<int, int, descending> d{};
  for (int i = 0; i < 300; ++i) mut d.insert(i, i);
  int want = 299;
  for (const int^ k : d.keys()) CHECK_EQ(*k, want--);
  CHECK_EQ(want, -1);
  CHECK_EQ(d.first().or_panic()->key, 299);
  CHECK_EQ(d[17], 17);

  M<float, int, total_float> f{};
  float nan = 0.0f;
  unsafe { nan = __builtin_nanf(""); }
  mut f.insert(nan, 1);
  mut f.insert(1.5f, 2);
  mut f.insert(nan, 3);
  mut f.insert(-1.0f, 4);
  CHECK_EQ(f.size(), 3u);
  CHECK_EQ(f[nan], 3);
  CHECK_EQ(f.first().or_panic()->value, 4);
  CHECK_EQ(f.last().or_panic()->value, 3);

  M<int, int, by_digit> b(by_digit{10});
  CHECK((mut b.insert(12, 1)).is_none());
  CHECK_EQ((mut b.insert(22, 2)).or_panic(), 1);
  mut b.insert(31, 3);
  CHECK_EQ(b.size(), 2u);
  CHECK_EQ(b.first().or_panic()->key, 31);
  CHECK_EQ(b.key_comp()->base, 10);
  // A copy keeps the order.
  M<int, int, by_digit> c = cpy b;
  CHECK(c.contains_key(1));
  M<int, int, by_digit> e = impl<M<int, int, by_digit>, std2::cloneable>::clone(b);
  CHECK(e.contains_key(1));

  M<string, int, no_case> s{};
  mut s.insert(string("Pear"), 1);
  mut s.insert(string("apple"), 2);
  CHECK_EQ((mut s.insert(string("PEAR"), 3)).or_panic(), 1);
  CHECK_EQ(s["pear"], 3);
  CHECK_EQ(s[string("APPLE")], 2);
  CHECK(s.first().or_panic()->key == string_view("apple"));

  M<string, int, by_length> l{};
  mut l.insert(string("aa"), 1);
  CHECK(l.contains_key(string("bb")));
}

template<template<class, class> class S>
void sets() safe {
  S<int, by_digit> a(by_digit{10});
  S<int, by_digit> b(by_digit{10});
  for (int i = 0; i < 5; ++i) mut a.insert(i);
  for (int i = 13; i < 17; ++i) mut b.insert(i);
  // 3 and 13 are the same key.
  CHECK_EQ(std2::set_union(a, b).size(), 7u);
  CHECK_EQ(std2::set_intersection(a, b).size(), 2u);
  CHECK_EQ(std2::set_difference(a, b).size(), 3u);
  CHECK_EQ(std2::set_symmetric_difference(a, b).size(), 5u);
  CHECK_EQ(std2::set_union(a, b).key_comp()->base, 10);
  S<int, descending> d{};
  for (int i = 0; i < 5; ++i) mut d.insert(i);
  CHECK(std2::format("{}", d) == string_view("{4, 3, 2, 1, 0}"));
}

struct salted {
  std::size_t salt;
  std::size_t operator()(const self^, const int^ k) safe {
    return ((std::size_t)*k ^ self->salt) * 31;
  }
};
// Every key hashes alike, which is slow but correct.
struct constant {
  std::size_t operator()(const self^, const string^ k) safe { return 7; }
  std::size_t operator()(const self^, const string_view^ k) safe { return 7; }
};
static_assert(finds_view<std2::unordered_map<string, int, constant>>);
static_assert(!finds_view<std2::unordered_map<int, int, salted>>);

void hashes() safe {
  std2::unordered_map<int, int, salted> m(salted{99});
  for (int i = 0; i < 500; ++i) mut m.insert(i, i);
  for (int i = 0; i < 500; ++i) CHECK_EQ(m[i], i);
  CHECK_EQ(m.hash_function()->salt, 99u);
  std2::unordered_map<int, int, salted> c = cpy m;
  CHECK_EQ(c[123], 123);
  CHECK((impl<std2::unordered_map<int, int, salted>, std2::equal>::eq(m, c)));

  std2::unordered_map<string, int, constant> k{};
  for (int i = 0; i < 40; ++i) mut k.insert(std2::to_string(i), i);
  CHECK_EQ(k["33"], 33);
  CHECK_EQ((mut k.remove("33")).or_panic(), 33);
  CHECK(k.get("33").is_none());

  std2::unordered_set<int, salted> a(salted{1});
  std2::unordered_set<int, salted> b(salted{1});
  for (int i = 0; i < 5; ++i) mut a.insert(i);
  for (int i = 3; i < 7; ++i) mut b.insert(i);
  CHECK_EQ(std2::set_union(a, b).size(), 7u);
  CHECK_EQ(std2::set_intersection(a, b).size(), 2u);
}

int main() safe {
  maps<std2::map>();
  maps<std2::flat_map>();
  sets<std2::set>();
  sets<std2::flat_set>();
  hashes();
  return 0;
}
