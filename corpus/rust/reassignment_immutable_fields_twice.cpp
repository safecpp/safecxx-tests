// Assigning to a field of an immutable tuple is rejected.
//
// Rust's "let x; x = (22, 44);" becomes a const tuple initialized in its
// declaration, since C++ has no deferred initialization of a const.
//
// Translated from rust-lang/rust tests/ui/borrowck/reassignment_immutable_fields_twice.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void var_then_field() safe {
  const (unsigned, unsigned) x = (22u, 44u); // expected-note {{variable 'x' declared const here}}
  x.0 = 1; // expected-error {{cannot assign to variable 'x' with const-qualified type 'const (unsigned int, unsigned int)'}}
}

// DIFFERS from rustc: rustc rejects assigning a field of an uninitialized,
// immutable tuple (and assigning it twice); this compiler accepts it.
// C++ has no deferred const, so the tuple is mutable here; the
// initialization is tracked per field.
void same_field_twice() safe {
  (unsigned, unsigned) x;
  x.0 = 1;
  x.0 = 22;
  x.1 = 44;
}

int main() safe { }
