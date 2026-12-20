// A variable assigned in only one arm of a match, the others falling
// through, is possibly uninitialized after it.
//
// Translated from rust-lang/rust tests/ui/borrowck/uninitalized-in-match-arm-issue-126133.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

choice E {
  A,
  B,
  C,
};

void foo(E e) safe {
  int bar; // expected-note {{'bar' declared here}}

  match(e) {
    .A if true => return;
    .A => return;
    .B => void();
    .C => void(bar = 5);
  };

  int _baz = bar; // expected-error {{cannot use potentially uninitialized object 'bar' of type 'int'}}
}

int main() safe { }
