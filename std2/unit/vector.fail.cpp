// What std2::vector hands out keeps the vector borrowed, so the uses that
// leave a std::vector's references and iterators dangling don't compile:
// changing the vector while an element, a slice or an iterator of it is in
// use, and using a vector after its elements were taken.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void front_then_push() safe {
  std2::vector<int> v { 1 };
  const int^ first = v.front(); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *first; // expected-note {{borrow later used here, through 'first'}}
}

void back_then_clear() safe {
  std2::vector<int> v { 1 };
  int^ last = mut v.back(); // expected-note {{mutable borrow of 'v' created here}}
  mut v.clear(); // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  *last = 2; // expected-note {{borrow later used here, through 'last'}}
}

void element_then_remove() safe {
  std2::vector<std2::string> v { };
  mut v.push_back(std2::string("a"));
  const std2::string^ s = v[0]; // expected-note {{shared borrow of 'v' created here}}
  mut v.remove(0); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  std::size_t n = s.size(); // expected-note {{borrow later used here, through 's'}}
}

void element_written_while_read() safe {
  std2::vector<int> v { 1, 2 };
  const int^ a = v[0]; // expected-note {{shared borrow of 'v' created here}}
  mut v[1] = 5; // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *a; // expected-note {{borrow later used here, through 'a'}}
}

void two_mutable_elements() safe {
  std2::vector<int> v { 1, 2 };
  int^ a = mut v[0]; // expected-note {{mutable borrow of 'v' created here}}
  int^ b = mut v[1]; // expected-error {{cannot mutably borrow 'v' while it is mutably borrowed}}
  *a = *b; // expected-note {{borrow later used here, through 'a'}}
}

void slice_then_reserve() safe {
  std2::vector<int> v { 1 };
  const [int; dyn]^ s = v.slice(); // expected-note {{shared borrow of 'v' created here}}
  mut v.reserve(100); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = s[0]; // expected-note {{borrow later used here, through 's'}}
}

void subslice_then_truncate() safe {
  std2::vector<int> v { 1, 2, 3 };
  const [int; dyn]^ s = std2::subslice(v.slice(), 1, 3); // expected-note {{shared borrow of 'v' created here}}
  mut v.truncate(1); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = s[0]; // expected-note {{borrow later used here, through 's'}}
}

void iterator_then_push() safe {
  std2::vector<int> v { 1 };
  auto it = v.iter(); // expected-note {{shared borrow of 'v' created here}}
  mut v.push_back(2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void slice_iterator_then_insert() safe {
  std2::vector<int> v { 1 };
  std2::slice_iterator<const int> it(v.slice()); // expected-note {{shared borrow of 'v' created here}}
  mut v.insert(0, 2); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  mut it.next(); // expected-note {{borrow later used here, through 'it'}}
}

void changed_inside_its_loop() safe {
  std2::vector<int> v { 1, 2 };
  for (const int^ x : v) { // expected-note {{shared borrow of 'v' created here}} expected-note {{borrow later used here}}
    if (*x == 1) mut v.push_back(3); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  }
}

void item_kept_past_a_change() safe {
  std2::vector<int> v { 1, 2 };
  auto it = v.iter(); // expected-note {{shared borrow of 'v' created here}}
  const int^ first = mut it.next().or_panic();
  mut v.shrink_to_fit(); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *first; // expected-note {{borrow later used here, through 'first'}}
}

void used_after_relocation() safe {
  std2::vector<int> v { 1 };
  std2::vector<int> w = rel v; // expected-note {{'v' relocated here}}
  std::size_t n = v.size(); // expected-error {{cannot use 'v' of type 'std2::vector<int>' after it was relocated}}
}

void used_after_consuming_loop() safe {
  std2::vector<int> v { 1 };
  for (int x : rel v) { } // expected-note {{'v' relocated here}}
  mut v.push_back(2); // expected-error {{cannot use 'v' of type 'std2::vector<int>' after it was relocated}}
}

void used_after_append() safe {
  std2::vector<int> v { 1 };
  std2::vector<int> other { 2 };
  mut v.append(rel other); // expected-note {{'other' relocated here}}
  std::size_t n = other.size(); // expected-error {{cannot use 'other' of type 'std2::vector<int>' after it was relocated}}
}

// The same code with each borrow finished before the change compiles.
void fine() safe {
  std2::vector<int> v { 1 };
  int x = *v.front();
  mut v.push_back(x);
  std::size_t n = (*v.slice())~length;
  mut v.reserve(n + 10);
  for (int^ y : ^v) *y += 1;
  mut v.clear();
  std2::vector<int> w = rel v;
  v = std2::vector<int> { };
  mut v.push_back(1);
}
