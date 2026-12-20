// Moving an element out of an array by indexing is rejected.
//
// S has a destructor so that, like the Rust struct, it is not Copy.
//
// Translated from rust-lang/rust tests/ui/borrowck/move-error-in-promoted-2.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

struct S { ~S() safe { } };

// DIFFERS from rustc: rustc rejects moving S out of the array temporary by
// indexing; this compiler accepts it, copying the element with S's
// implicit copy constructor without a 'cpy' (the element is an xvalue,
// so the rule against implicit copies from lvalues does not apply).
void foo() safe {
  const (S,)^ _ = ^const ([S; 1] { S { } }[0],);
}

int main() safe { }
