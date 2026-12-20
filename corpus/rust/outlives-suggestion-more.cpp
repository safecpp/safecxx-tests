// Returning borrows in a tuple whose element lifetimes the parameters' do not
// outlive is rejected, with a suggested outlives-constraint for each.
//
// Rust's usize is unsigned long.
//
// Translated from rust-lang/rust tests/ui/nll/outlives-suggestion-more.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// Should suggest: 'a: 'c, 'b: 'd
// DIFFERS from rustc: rustc requires only a : c and b : d; this compiler
// also requires a : d, b : c, c : d and d : c, because the elements of a
// tuple type share one lifetime. Reduced: with "where a : c, b : d" rustc
// accepts returning (x, y) as (&'c usize, &'d usize); this compiler rejects
// it.
auto foo1/(a, b, c, d)(const unsigned long^/a x, const unsigned long^/b y) safe
    -> (const unsigned long^/c, const unsigned long^/d) {
  // expected-note@-2 {{declare it with the outlives-constraint 'a : c'}}
  // expected-note@-3 {{declare it with the outlives-constraint 'a : d'}}
  // expected-note@-4 {{declare it with the outlives-constraint 'b : c'}}
  // expected-note@-5 {{declare it with the outlives-constraint 'b : d'}}
  // expected-note@-6 {{declare it with the outlives-constraint 'c : d'}}
  // expected-note@-7 {{declare it with the outlives-constraint 'd : c'}}
  return (x, y); // expected-error {{/a must outlive /c}} \
                 // expected-error {{/a must outlive /d}} \
                 // expected-error {{/b must outlive /c}} \
                 // expected-error {{/b must outlive /d}} \
                 // expected-error {{/c must outlive /d}} \
                 // expected-error {{/d must outlive /c}}
}

// Should suggest: 'a: 'c and use 'static instead of 'b
// rustc's "one or more lifetime errors" summary has no counterpart here.
// DIFFERS from rustc: rustc does not require c : static; this compiler does,
// because the elements of a tuple type share one lifetime.
auto foo2/(a, b, c)(const unsigned long^/a x, const unsigned long^/b y) safe
    -> (const unsigned long^/c, const unsigned long^/static) {
  // expected-note@-2 {{declare it with the outlives-constraint 'a : static'}}
  // expected-note@-3 {{declare it with the outlives-constraint 'b : static'}}
  // expected-note@-4 {{declare it with the outlives-constraint 'c : static'}}
  return (x, y); // expected-error {{/a must outlive /static}} \
                 // expected-error {{/b must outlive /static}} \
                 // expected-error {{/c must outlive /static}}
}

// Should suggest: 'a and 'b are the same and use 'static instead of 'c
// rustc's "one or more lifetime errors" summary has no counterpart here.
// DIFFERS from rustc: rustc requires a : b, b : a and c : static; this
// compiler requires a, b and c each to outlive /static, because the elements
// of a tuple type share one lifetime.
auto foo3/(a, b, c, d, e)(
    const unsigned long^/a x,
    const unsigned long^/b y,
    const unsigned long^/c z) safe
    -> (const unsigned long^/b, const unsigned long^/a, const unsigned long^/static) {
  // expected-note@-5 {{declare it with the outlives-constraint 'a : static'}}
  // expected-note@-6 {{declare it with the outlives-constraint 'b : static'}}
  // expected-note@-7 {{declare it with the outlives-constraint 'c : static'}}
  return (x, y, z); // expected-error {{/a must outlive /static}} \
                    // expected-error {{/b must outlive /static}} \
                    // expected-error {{/c must outlive /static}}
}

int main() safe { }
