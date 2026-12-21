// A ranged-for over a container, slice or array keeps it borrowed for the loop, and
// the ordered and hash containers have no mutable form: changing a key in
// place would break their order or put it in the wrong bucket.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void deque_changed_in_loop() safe {
  std2::deque<int> d{};
  mut d.push_back(1);
  for (const int^ e : d) { // expected-note {{shared borrow of 'd' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut d.push_back(*e); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  }
}

void slice_used_while_mutably_iterated() safe {
  std2::vector<int> v{1, 2};
  [int; dyn]^ s = mut v.slice();
  for (int^ e : s) { // expected-note {{mutable borrow}}
    int n = (*s)~length; // expected-error {{while it is mutably borrowed}}
    *e = 0; // expected-note {{borrow later used here, through 'e'}}
  }
}

struct owned {
  std2::string s;
};

void array_consumed_then_used() safe {
  [owned; 2] a { owned{std2::string("x")}, owned{std2::string("y")} };
  for (owned e : rel a) { } // expected-note {{'a' relocated here}}
  size_t n = a[0].s.size(); // expected-error {{after it was relocated}}
}

void array_written_while_iterated() safe {
  [int; 2] a { 1, 2 };
  for (const int^ e : ^const a) { // expected-note {{shared borrow of 'a' created here}} expected-note {{borrow later used here, through '__iter1'}}
    a[1] = *e; // expected-error {{cannot write to 'a[1]' while it is borrowed}}
  }
}

void map_consumed_then_used() safe {
  std2::map<int, int> m{};
  for (std2::map_entry<int, int> e : rel m) { } // expected-note {{'m' relocated here}}
  mut m.insert(1, 1); // expected-error {{after it was relocated}}
}

// expected-error@*:* {{a map can't be iterated for writing, since its keys must not change; iterate it shared, or use for_each or get_mut}}
void map_mutable() safe {
  std2::map<int, int> m{};
  for (const std2::map_entry<int, int>^ e : ^m) { } // expected-note {{requested here}}
}

// expected-error@*:* {{a set can't be iterated for writing}}
void set_mutable() safe {
  std2::set<int> s{};
  for (const int^ k : ^s) { } // expected-note {{requested here}}
}

// expected-error@*:* {{an unordered_map can't be iterated for writing}}
void unordered_map_mutable() safe {
  std2::unordered_map<int, int> m{};
  for (const std2::map_entry<int, int>^ e : ^m) { } // expected-note {{requested here}}
}

// expected-error@*:* {{an unordered_set can't be iterated for writing}}
void unordered_set_mutable() safe {
  std2::unordered_set<int> s{};
  for (const int^ k : ^s) { } // expected-note {{requested here}}
}
