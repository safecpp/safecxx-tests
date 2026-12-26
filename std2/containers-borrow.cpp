// Borrows handed out by the std2 additions keep their source borrowed, so
// the misuse that leaves std's iterators and references dangling is a
// compile error: changing a container while an element is borrowed,
// clearing a string while it is being split, and holding the data of a
// mutex across a wait on a condition variable.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int value(std2::optional<const int^> v) safe {
  return match(v) -> int { .some(x) => *x; .none => 0; };
}

void map_changed_while_borrowed() safe {
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 10);
  int k = 1;
  std2::optional<const int^> v = m.get(k); // expected-note {{shared borrow of 'm' created here}}
  mut m.insert(2, 20); // expected-error {{cannot mutably borrow 'm' while it is borrowed}}
  value(rel v); // expected-note {{borrow later used here, through 'v'}}
}

void map_changed_while_iterating() safe {
  std2::unordered_map<int, int> m{};
  mut m.insert(1, 10);
  auto it = m.iter(); // expected-note {{shared borrow of 'm' created here}}
  mut m.clear(); // expected-error {{cannot mutably borrow 'm' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void deque_changed_while_borrowed() safe {
  std2::deque<int> d{};
  mut d.push_back(1);
  const int^ first = d.front(); // expected-note {{shared borrow of 'd' created here}}
  mut d.push_front(0); // expected-error {{cannot mutably borrow 'd' while it is borrowed}}
  int x = *first; // expected-note {{borrow later used here, through 'first'}}
}

void set_changed_while_borrowed() safe {
  std2::flat_set<int> s{};
  mut s.insert(1);
  const [int; dyn]^ keys = s.slice(); // expected-note {{shared borrow of 's' created here}}
  mut s.insert(2); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  int x = keys[0]; // expected-note {{borrow later used here, through 'keys'}}
}

void string_cleared_while_split() safe {
  std2::string s("a,b");
  auto pieces = s.str().split(","); // expected-note {{shared borrow of 's' created here}}
  mut s.clear(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut pieces.next(); // expected-note {{borrow later used here, through 'pieces'}}
}

void data_held_across_wait(const std2::mutex<int>^ m, const std2::condition_variable^ cv) safe {
  auto guard = m.lock();
  int^ data = mut guard.borrow(); // expected-note {{mutable borrow of 'guard' created here}}
  mut guard.wait(cv); // expected-error {{cannot mutably borrow 'guard' while it is mutably borrowed}}
  *data = 1; // expected-note {{borrow later used here, through 'data'}}
}

void weak_does_not_borrow() safe {
  std2::rc<int> r(1);
  auto w = r.downgrade();
  drp r;
  bool gone = w.upgrade().is_none();
}

void fine(const std2::mutex<int>^ m, const std2::condition_variable^ cv) safe {
  std2::unordered_map<int, int> map{};
  mut map.insert(1, 10);
  int k = 1;
  int got = value(map.get(k));
  mut map.insert(2, got);
  auto guard = m.lock();
  while (*guard == 0) mut guard.wait(cv);
  *mut guard = 0;
}

// A lock guard stays on the thread that locked, an rc's weak reference is
// as thread-bound as the rc, and an arc's goes where the arc can.
static_assert(!impl<std2::mutex<int>::lock_guard, std2::send>);
static_assert(!impl<std2::rc<int>::weak, std2::send>);
static_assert(!impl<std2::rc<int>::weak, std2::sync>);
static_assert(impl<std2::arc<int>::weak, std2::send>);
static_assert(impl<std2::condition_variable, std2::sync>);
