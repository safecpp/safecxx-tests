// std2::unordered_map and unordered_set: every borrow they hand out keeps
// the container borrowed. Changing it while a value, an entry or an
// iterator is still in use is a compile-time error, where
// std::unordered_map leaves a reference or iterator that a rehash has
// invalidated.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using entry = std2::map_entry<int, int>;

int read(const int^ v) safe { return *v; }

// The insert may rehash and move every entry.
void get(std2::unordered_map<int, int>^ m, int k) safe {
  std2::optional<const int^> v = m.get(k); // expected-note {{shared borrow of '*m' created here}}
  mut m.insert(2, 20); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read((rel v).or_panic()); // expected-note {{borrow later used here, through 'v'}}
}

void get_then_reserve(std2::unordered_map<int, int>^ m, int k) safe {
  const int^ v = m.get(k).or_panic(); // expected-note {{shared borrow of '*m' created here}}
  mut m.reserve(1000); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read(v); // expected-note {{borrow later used here, through 'v'}}
}

void get_mut(std2::unordered_map<int, int>^ m, int k) safe {
  int^ v = mut m.get_mut(k).or_panic(); // expected-note {{mutable borrow of '*m' created here}}
  mut m.remove(k); // expected-error {{cannot mutably borrow '*m' while it is mutably borrowed}}
  *v = 1; // expected-note {{borrow later used here, through 'v'}}
}

void get_mut_twice(std2::unordered_map<int, int>^ m, int j, int k) safe {
  int^ a = mut m.get_mut(j).or_panic(); // expected-note {{mutable borrow of '*m' created here}}
  int^ b = mut m.get_mut(k).or_panic(); // expected-error {{cannot mutably borrow '*m' while it is mutably borrowed}}
  *a = *b; // expected-note {{borrow later used here, through 'a'}}
}

void iter(std2::unordered_map<int, int>^ m) safe {
  auto it = m.iter(); // expected-note {{shared borrow of '*m' created here}}
  mut m.clear(); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

// An entry from the iterator outlives the iterator but not the map.
void entry_from_iter(std2::unordered_map<int, int>^ m) safe {
  auto it = m.iter(); // expected-note {{shared borrow of '*m' created here}}
  const entry^ e = mut it.next().or_panic();
  drp it;
  mut m.insert(9, 9); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read(^const e->value); // expected-note {{borrow later used here, through 'e'}}
}

void set_iter(std2::unordered_set<int>^ s) safe {
  auto it = s.iter(); // expected-note {{shared borrow of '*s' created here}}
  mut s.insert(1); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void set_key(std2::unordered_set<int>^ s, int k) safe {
  auto it = s.iter(); // expected-note {{shared borrow of '*s' created here}}
  const int^ key = mut it.next().or_panic();
  drp it;
  mut s.remove(k); // expected-error {{cannot mutably borrow '*s' while it is borrowed}}
  read(key); // expected-note {{borrow later used here, through 'key'}}
}

const int^ dangling(const int^ k) safe {
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 10);
  return m.get(k).or_panic(); // expected-error {{cannot drop 'm' while it is borrowed}} expected-note {{shared borrow of 'm' created here}}
}

// None of this is an error: the borrow is finished before the change.
void fine(std2::unordered_map<int, int>^ m, std2::unordered_set<int>^ s, int k) safe {
  int v = read(m.get(k).or_panic());
  mut m.insert(2, v);
  *mut m.get_mut(k).or_panic() = 3;
  auto entries = m.iter();
  int key = mut entries.next().or_panic()->key;
  mut m.remove(key);
  auto keys = s.iter();
  int first = *mut keys.next().or_panic();
  mut s.remove(first);
}
