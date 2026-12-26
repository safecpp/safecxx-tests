// std2::flat_map: every borrow it hands out keeps the map borrowed. Changing
// the map while a value, an entry, the entries, an iterator or the borrow that
// for_each passes is still in use is a compile-time error, where std::map
// leaves a dangling reference or iterator.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using entry = std2::map_entry<int, int>;

int read(const int^ v) safe { return *v; }

void get(std2::flat_map<int, int>^ m, int k) safe {
  std2::optional<const int^> v = m.get(k); // expected-note {{shared borrow of '*m' created here}}
  mut m.insert(2, 20); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read((rel v).or_panic()); // expected-note {{borrow later used here, through 'v'}}
}

void get_mut(std2::flat_map<int, int>^ m, int k) safe {
  int^ v = mut m.get_mut(k).or_panic(); // expected-note {{mutable borrow of '*m' created here}}
  mut m.clear(); // expected-error {{cannot mutably borrow '*m' while it is mutably borrowed}}
  *v = 1; // expected-note {{borrow later used here, through 'v'}}
}

// A second mutable borrow of a value is refused too.
void get_mut_twice(std2::flat_map<int, int>^ m, int k) safe {
  int^ a = mut m.get_mut(k).or_panic(); // expected-note {{mutable borrow of '*m' created here}}
  int^ b = mut m.get_mut(k).or_panic(); // expected-error {{cannot mutably borrow '*m' while it is mutably borrowed}}
  *a = *b; // expected-note {{borrow later used here, through 'a'}}
}

void first(std2::flat_map<int, int>^ m, int k) safe {
  const entry^ e = m.first().or_panic(); // expected-note {{shared borrow of '*m' created here}}
  mut m.remove(k); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read(^const e->value); // expected-note {{borrow later used here, through 'e'}}
}

void last(std2::flat_map<int, int>^ m) safe {
  const entry^ e = m.last().or_panic(); // expected-note {{shared borrow of '*m' created here}}
  mut m.insert(9, 9); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read(^const e->key); // expected-note {{borrow later used here, through 'e'}}
}

void entries(std2::flat_map<int, int>^ m) safe {
  const [entry; dyn]^ all = m.entries(); // expected-note {{shared borrow of '*m' created here}}
  mut m.insert(9, 9); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  read(^const all[0].value); // expected-note {{borrow later used here, through 'all'}}
}

void iter(std2::flat_map<int, int>^ m) safe {
  auto it = m.iter(); // expected-note {{shared borrow of '*m' created here}}
  mut m.clear(); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void loop(std2::flat_map<int, int>^ m) safe {
  for (const entry^ e : m.iter()) { // expected-note {{shared borrow of '*m' created here}} expected-note {{borrow later used here, through '__iter1'}}
    mut m.insert(e->key + 1, 0); // expected-error {{cannot mutably borrow '*m' while it is borrowed}}
  }
}

// for_each holds the map mutably while it runs, so the callable can't
// read the map through another borrow.
void for_each_reentrant(std2::flat_map<int, int>^ m) safe {
  const std2::flat_map<int, int>^ view = ^const *m; // expected-note {{shared borrow of '*m' created here}}
  mut m.for_each([view](const int^ key, int^ value) safe { *value = (int)view.size(); }); // expected-error {{cannot mutably borrow '*m' while it is borrowed}} expected-note {{borrow later used here}}
}

// A value out of a map that has gone.
const int^ dangling(const int^ k) safe {
  std2::flat_map<int, int> m{};
  mut m.insert(1, 10);
  return m.get(k).or_panic(); // expected-error {{cannot drop 'm' while it is borrowed}} expected-note {{shared borrow of 'm' created here}}
}

// None of this is an error: the borrow is finished before the change.
void fine(std2::flat_map<int, int>^ m, int k) safe {
  int v = read(m.get(k).or_panic());
  mut m.insert(2, v);
  *mut m.get_mut(k).or_panic() = 3;
  mut m.clear();
  int key = m.first().or_panic()->key;
  mut m.remove(key);
}
