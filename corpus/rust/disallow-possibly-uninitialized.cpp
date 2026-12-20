// Assigning one field of an uninitialized tuple (partial initialization) is
// rejected by rustc.
//
// Rust shadows t with a new "let mut t" for each case; here each declaration
// is in its own block.
//
// Translated from rust-lang/rust tests/ui/borrowck/disallow-possibly-uninitialized.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects each first assignment to a field of an
// uninitialized tuple (E0381); this compiler accepts partial initialization
// and tracks the fields separately.
int main() safe {
  {
    (unsigned long, unsigned long) t;
    t.0 = 1; // rustc: ERROR E0381
    t.1 = 1;
  }
  {
    (unsigned long, unsigned long) t;
    t.1 = 1; // rustc: ERROR E0381
    t.0 = 1;
  }
  {
    (unsigned long, unsigned long) t;
    t.0 = 1; // rustc: ERROR E0381
  }
  {
    (unsigned long,) t;
    t.0 = 1; // rustc: ERROR E0381
  }
}
