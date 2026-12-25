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
auto foo1/(a, b, c, d)(const unsigned long^/a x, const unsigned long^/b y) safe
    -> (const unsigned long^/c, const unsigned long^/d) {
  // expected-note@-2 {{declare it with the outlives-constraint 'a : c'}}
  // expected-note@-3 {{declare it with the outlives-constraint 'b : d'}}
  return (x, y); // expected-error {{/a must outlive /c}} \
                 // expected-error {{/b must outlive /d}}
}

// Should suggest: 'a: 'c and use 'static instead of 'b
// rustc's "one or more lifetime errors" summary has no counterpart here.
auto foo2/(a, b, c)(const unsigned long^/a x, const unsigned long^/b y) safe
    -> (const unsigned long^/c, const unsigned long^/static) {
  // expected-note@-2 {{declare it with the outlives-constraint 'a : c'}}
  // expected-note@-3 {{declare it with the outlives-constraint 'b : static'}}
  return (x, y); // expected-error {{/a must outlive /c}} \
                 // expected-error {{/b must outlive /static}}
}

// Should suggest: 'a and 'b are the same and use 'static instead of 'c
// rustc's "one or more lifetime errors" summary has no counterpart here.
auto foo3/(a, b, c, d, e)( // expected-warning {{lifetime parameter 'd' of the function isn't used}} expected-warning {{lifetime parameter 'e' of the function isn't used}}
    const unsigned long^/a x,
    const unsigned long^/b y,
    const unsigned long^/c z) safe
    -> (const unsigned long^/b, const unsigned long^/a, const unsigned long^/static) {
  // expected-note@-5 {{declare it with the outlives-constraint 'a : b'}}
  // expected-note@-6 {{declare it with the outlives-constraint 'b : a'}}
  // expected-note@-7 {{declare it with the outlives-constraint 'c : static'}}
  return (x, y, z); // expected-error {{/a must outlive /b}} \
                    // expected-error {{/b must outlive /a}} \
                    // expected-error {{/c must outlive /static}}
}

int main() safe { }
