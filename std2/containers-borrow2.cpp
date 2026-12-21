// More borrows that keep their source locked: map::first, the lines and
// characters of a string, the keys of an unordered_set, and the top of a
// stack or priority_queue. Changing the source while one is in use is a
// compile error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void map_changed_while_first_borrowed() safe {
  std2::map<int, int> m{};
  mut m.insert(1, 10);
  auto first = m.first(); // expected-note {{shared borrow of 'm' created here}}
  mut m.insert(0, 5); // expected-error {{cannot mutably borrow 'm' while it is borrowed}}
  bool has = first.is_some(); // expected-note {{borrow later used here, through 'first'}}
}

void string_changed_while_reading_lines() safe {
  std2::string s("a\nb");
  auto lines = s.str().lines(); // expected-note {{shared borrow of 's' created here}}
  mut s.pop_back(); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut lines.next(); // expected-note {{borrow later used here, through 'lines'}}
}

void string_changed_while_reading_chars() safe {
  std2::string s("ab");
  auto chars = s.str().chars(); // expected-note {{shared borrow of 's' created here}}
  mut s.replace(0, 1, "x"); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut chars.next(); // expected-note {{borrow later used here, through 'chars'}}
}

void set_changed_while_iterating() safe {
  std2::unordered_set<int> s{};
  mut s.insert(1);
  auto keys = s.iter(); // expected-note {{shared borrow of 's' created here}}
  mut s.insert(2); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  mut keys.next(); // expected-note {{borrow later used here, through 'keys'}}
}

void stack_changed_while_top_borrowed() safe {
  std2::stack<int> s{};
  mut s.push(1);
  const int^ top = s.top(); // expected-note {{shared borrow of 's' created here}}
  mut s.push(2); // expected-error {{cannot mutably borrow 's' while it is borrowed}}
  int x = *top; // expected-note {{borrow later used here, through 'top'}}
}

void queue_changed_while_top_borrowed() safe {
  std2::priority_queue<int> q{};
  mut q.push(1);
  const int^ top = q.top(); // expected-note {{shared borrow of 'q' created here}}
  mut q.pop(); // expected-error {{cannot mutably borrow 'q' while it is borrowed}}
  int x = *top; // expected-note {{borrow later used here, through 'top'}}
}

void map_borrowed_again_inside_for_each(std2::map<int, int>^ m) safe {
  mut m.for_each([m](const int^ k, int^ v) safe { }); // expected-error 2 {{cannot mutably borrow '*m' while it is mutably borrowed}} expected-note 2 {{mutable borrow of '*m' created here}} expected-note 2 {{borrow later used here}}
}

void fine() safe {
  std2::map<int, int> m{};
  mut m.insert(1, 10);
  int smallest = m.first().or_panic()->key;
  mut m.insert(0, smallest);
  std2::priority_queue<int> q{};
  mut q.push(1);
  int top = *q.top();
  mut q.push(top + 1);
}

// The new lock types are shared between threads; a file goes to another
// thread but std2's containers don't.
static_assert(impl<std2::once_flag, std2::sync>);
static_assert(impl<std2::latch, std2::sync>);
static_assert(impl<std2::atomic_flag, std2::sync>);
static_assert(impl<std2::file, std2::send>);
static_assert(!impl<std2::shared_mutex<int>::shared_lock_guard, std2::send>);
