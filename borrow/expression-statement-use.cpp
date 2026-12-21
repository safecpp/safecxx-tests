// An expression statement whose expression names a place (`p;`, `*p;`,
// `s[0];`) reads it, as rustc reads the place of an expression statement:
// it uses the borrows it goes through, so it conflicts with a change made
// while they are borrowed, and it is a use of a relocated variable. `(void)x`
// is not a read: like Rust's `let _ = x;`, it names a value without using it.
// REQUIRES: safecxx, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-unused-value -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

void slice_element() safe {
  std2::vector<int> v{1, 2, 3};
  const [int; dyn]^ middle = v.slice();
  mut v.push_back(6); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  middle[0];
}

void deref() safe {
  std2::vector<int> v{1, 2, 3};
  const int^ p = v[0];
  mut v.push_back(6); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  *p;
}

void borrow_itself() safe {
  std2::vector<int> v{1, 2, 3};
  const int^ p = v[0];
  mut v.push_back(6); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  p;
}

void in_a_loop_increment() safe {
  std2::vector<int> v{1, 2, 3};
  const int^ p = v[0];
  mut v.push_back(6); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  for (int i = 0; i < 1; *p)
    ++i;
}

void after_relocation() safe {
  std2::string s("x");
  std2::string t = rel s;
  s; // expected-error {{after it was relocated}}
}

// Not a use.
void cast_to_void() safe {
  std2::vector<int> v{1, 2, 3};
  const int^ p = v[0];
  mut v.push_back(6);
  (void)*p;
}

// The expression's value used, as before.
void value_used() safe {
  std2::vector<int> v{1, 2, 3};
  const int^ p = v[0];
  mut v.push_back(6); // expected-error {{cannot mutably borrow 'v' while it is borrowed}}
  int x = *p;
}
