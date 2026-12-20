// Matching on an uninitialized variable is rejected.
//
// A match arm is an expression, so the second arm's block, which borrows
// a local of its own, becomes an immediately called lambda.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-62107-match-arm-scopes.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

int main() safe {
  int e; // expected-note {{'e' declared here}}
  match(e) { // expected-error {{cannot use uninitialized object 'e' of type 'int'}}
    ^const u if true => void();
    ^const v if true => void([]() safe {
      int tx = 0;
      const int^ _ = ^const tx;
    }());
    _ => void();
  };
}
