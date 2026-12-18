// Relations between the lifetimes of a signature: returning y as /a needs
// /b : /a, which may be declared, implied by the parameter types (a borrow
// can't outlive what it refers to), or follow transitively.
//
// Translated from rust-lang/rust tests/ui/nll/polonius/subset-relations.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// Returning y requires /b : /a, which isn't known.
auto missing_subset/(a, b)(const int^/a x, const int^/b y) -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a'}}
  return y; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

// /b : /a is declared.
auto valid_subset/(a, b where b : a)(const int^/a x, const int^/b y)
    -> const int^/a {
  return y;
}

// x's type implies /b : /a.
auto implied_bounds_subset/(a, b)(const int^/b ^/a x) -> const int^/a {
  return *x;
}

// /b : /a is declared and /a : /c is implied, so /b : /c.
auto transitively_valid_subset/(a, b, c where b : a)(const int^/a ^/c x,
                                                     const int^/b y)
    -> const int^/c {
  return y;
}
