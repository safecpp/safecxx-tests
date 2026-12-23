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

int main() safe {
  int _a = 3;
  int^ b = ^_a; // expected-note {{mutable borrow of '_a' created here}}
  {
    const int^ c = ^const *b;
    _a = 4; // expected-error {{cannot write to '_a' while it is mutably borrowed}}
    drp c; // expected-note {{borrow later used here, through 'c'}}
  }
  drp b;
}
