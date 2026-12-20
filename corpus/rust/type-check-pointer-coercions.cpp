// Converting a borrow, or an array of borrows, to a raw pointer keeps the
// lifetimes of the pointee type: a pointer to a /a borrow can't become a
// pointer to a /b borrow unless /a outlives /b (both ways for a mutable
// pointee, which is invariant).
//
// Rust coerces &T and &mut T to raw pointers implicitly; here the borrow is
// converted with &*x. Rust's "&[x; 3]" borrows a temporary array; here the
// array is a named local. Rust casts the array borrow to a pointer to its
// element type; here the pointer is taken to the first element.
//
// Translated from rust-lang/rust tests/ui/nll/type-check-pointer-coercions.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-slice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto shared_to_const/(a, b)(const int^ const/a ^ x) safe -> const int^ const/b * { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  return &*x; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}

auto unique_to_const/(a, b)(const int^/a ^ x) safe -> const int^ const/b * { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  return &*x; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}

// rustc's "one or more lifetime errors" summary has no counterpart here.
auto unique_to_mut/(a, b)(const int^/a ^ x) safe -> const int^/b * {
  // expected-note@-1 {{declare it with the outlives-constraint 'a : b'}}
  // expected-note@-2 {{declare it with the outlives-constraint 'b : a'}}
  // Two errors because *mut is invariant
  return &*x; // expected-error {{lifetime may not live long enough: /a must outlive /b}} \
              // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

auto mut_to_const/(a, b)(const int^/a * x) safe -> const int^ const/b * { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  return x; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
}

auto array_elem/(a, b)(const int^/a x) safe -> const int^ const/b * { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  [const int^; 3] arr { x, x, x }; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
  const [const int^; 3]^ z = ^const arr;
  const int^ const* y = (const int^ const*)&(*z)[0];
  return y;
}

auto array_coerce/(a, b)(const int^/a x) safe -> const [const int^/b; 3]* { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  [const int^; 3] arr { x, x, x }; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
  const [const int^; 3]^ z = ^const arr;
  const [const int^; 3]* y = (const [const int^; 3]*)&*z;
  return y;
}

auto nested_array/(a, b)(const int^/a x) safe -> const [const int^/b; 2]* { // expected-note {{declare it with the outlives-constraint 'a : b'}}
  [[const int^; 2]; 3] arr { x, x, x, x, x, x }; // expected-error {{lifetime may not live long enough: /a must outlive /b}}
  const [[const int^; 2]; 3]^ z = ^const arr;
  const [const int^; 2]* y = (const [const int^; 2]*)&(*z)[0];
  return y;
}

int main() safe { }
