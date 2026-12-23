// What split_at, get, chunks and windows give borrows what the slice
// borrows: it can't outlive the elements, and mutable pieces exclude every
// other use of them. A mutable chunks iterator can't be copied. The same for
// the borrows as_ref, as_mut and make_mut give; make_mut needs a type that can
// be copied.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>
// expected-note@std2/core.h:* {{copy constructor of 'chunks_iterator<int>' is implicitly deleted}}
// expected-note@std2/core.h:* {{because 'is_clone_v<int ^>' evaluated to false}}

void halves_and_the_vector() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  auto [low, high] = std2::split_at(mut v.slice(), 2); // expected-note {{mutable borrow of 'v' created here}}
  int x = v[0]; // expected-error {{cannot borrow 'v' while it is mutably borrowed}}
  low[0] = high[0] + x; // expected-note {{borrow later used here}}
}

void chunk_outlives() safe {
  std2::optional<const [int; dyn]^> c = .none;
  {
    std2::vector<int> v { 1, 2, 3, 4 };
    auto it = std2::chunks(v.slice(), 2); // expected-note {{shared borrow of 'v' created here}}
    c = mut it.next();
  } // expected-error {{cannot drop 'v' while it is borrowed}}
  bool b = c.is_some(); // expected-note {{borrow later used here, through 'c'}}
}

void push_while_windowed() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  auto it = std2::windows(v.slice(), 2); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(5); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  auto w = mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void element_and_clear() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  auto e = std2::first(v.slice()); // expected-note {{shared borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  bool b = e.is_some(); // expected-note {{borrow later used here, through 'e'}}
}

void chunks_written_twice() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  auto it = std2::chunks(mut v.slice(), 2);
  auto copy = cpy it; // expected-error {{call to implicitly-deleted copy constructor of 'chunks_iterator<int>}}
}

void write_through_shared() safe {
  std2::vector<int> v { 1, 2, 3, 4 };
  *std2::first(v.slice()).or_panic() = 1; // expected-error {{read-only variable is not assignable}}
  std2::split_at(v.slice(), 1).first[0] = 1; // expected-error {{read-only variable is not assignable}}
}

void optional_borrow_outlives() safe {
  std2::optional<const int^> r = .none;
  {
    std2::optional<int> o = .some(1);
    r = o.as_ref(); // expected-note {{shared borrow of 'o' created here}}
  } // expected-error {{'o' goes out of scope while it is still borrowed}}
  bool b = r.is_some(); // expected-note {{borrow later used here, through 'r'}}
}

void optional_taken_while_borrowed() safe {
  std2::optional<int> o = .some(1);
  auto r = mut o.as_mut(); // expected-note {{mutable borrow of 'o' created here}}
  auto t = mut o.take(); // expected-error {{cannot mutably borrow 'o' while it is mutably borrowed}}
  bool b = r.is_some(); // expected-note {{borrow later used here, through 'r'}}
}

void shared_value_while_written() safe {
  std2::rc<int> a(1);
  int^ w = mut a.make_mut(); // expected-note {{mutable borrow of 'a' created here}}
  std2::rc<int> b = cpy a; // expected-error {{cannot borrow 'a' while it is mutably borrowed}}
  *w = 2; // expected-note {{borrow later used here, through 'w'}}
}

void make_mut_needs_a_copy(std2::rc<int^>^ a) safe {
  auto w = mut a.make_mut(); // expected-error {{invalid reference to function 'make_mut': constraints not satisfied}}
}
