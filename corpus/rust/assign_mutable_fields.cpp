// Assigning the fields of an uninitialized tuple one by one: rustc rejects
// it (it doesn't track partial initialization, FIXME #54987); this compiler
// accepts it, since every field is assigned before any use.
//
// Rust's drop(x.0) becomes a call to a by-value helper.
//
// Translated from rust-lang/rust tests/ui/borrowck/assign_mutable_fields.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// expected-no-diagnostics

template <class T>
void drop(T) safe {}

// DIFFERS from rustc: rustc rejects assigning a field of the uninitialized
// x; this compiler accepts it. It tracks initialization per field, and both
// fields are assigned before x or its fields are used. Not unsound: using x
// with only x.0 assigned is rejected.
void assign_both_fields_and_use() safe {
  (unsigned, unsigned) x;
  x.0 = 1;
  x.1 = 22;
  drop(x.0);
  drop(x.1);
}

// DIFFERS from rustc: rustc rejects assigning a field of the uninitialized
// x; this compiler accepts it. It tracks initialization per field, and both
// fields are assigned before x or its fields are used. Not unsound: using x
// with only x.0 assigned is rejected.
void assign_both_fields_the_use_var() safe {
  (unsigned, unsigned) x;
  x.0 = 1;
  x.1 = 22;
  drop(x);
}

int main() safe { }
