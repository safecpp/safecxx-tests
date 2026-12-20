// Assigning the fields of an uninitialized tuple one by one, then using
// them or the whole tuple.
//
// Translated from rust-lang/rust tests/ui/borrowck/reassignment_immutable_fields.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

void drop(unsigned) safe { }
void drop((unsigned, unsigned)) safe { }

// DIFFERS from rustc: rustc rejects assigning a field of an uninitialized
// tuple (partial initialization, not yet supported there); this compiler
// accepts it, tracking initialization per field. Sound: a read of a field
// or of the whole tuple before every part is assigned is still rejected.
void assign_both_fields_and_use() safe {
  (unsigned, unsigned) x;
  x.0 = 1;
  x.1 = 22;
  drop(x.0);
  drop(x.1);
}

// DIFFERS from rustc: as above.
void assign_both_fields_the_use_var() safe {
  (unsigned, unsigned) x;
  x.0 = 1;
  x.1 = 22;
  drop(x);
}

int main() safe { }
