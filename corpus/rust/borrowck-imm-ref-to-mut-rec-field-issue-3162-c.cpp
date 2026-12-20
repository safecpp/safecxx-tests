// Assigning to a variable is rejected while a shared reborrow through a
// mutable borrow of it is still in use.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-imm-ref-to-mut-rec-field-issue-3162-c.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

// expected-no-diagnostics

// DIFFERS from rustc: rustc rejects the assignment, since drop(c) later
// uses c; this compiler accepts it, because "drp" of a plain borrow (which
// has no destructor) doesn't count as a use. Nothing reads through c, so
// this is not unsound; "rel c" in place of "drp c" is rejected, and so is
// "drp" of a struct with a destructor that holds the borrow.
int main() safe {
  int _a = 3;
  int^ b = ^_a;
  {
    const int^ c = ^const *b;
    _a = 4;
    drp c;
  }
  drp b;
}
