// A variable assigned only on some paths through a loop, or through a match
// with a guarded arm, is possibly uninitialized where it is read.
//
// Rust's "if let Some(token) = iter.next() { ... } else { break; }" is a
// match with a breaking arm; arms with several statements are
// comma-separated expressions.
//
// Translated from rust-lang/rust tests/ui/borrowck/branch-condition-flow-issue-156494.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::vector<int> v1 { 1, 2, 3 };
  std2::slice_iterator<const int> iter = v1.iter();
  bool first_encounter = true;
  int token;
  int following_token; // expected-note {{'following_token' declared here}}
  while (true) {
    if (first_encounter) {
      match (mut iter.next()) {
        .some(token) => match (mut iter.next()) {
          .some(temp) => void(following_token = *temp), void(first_encounter = false),
                         std2::println("{} followed by {}", *token, following_token);
          _ => std2::println("{} is last", *token);
        };
        .none => break;
      };
    } else {
      token = following_token; // expected-error {{cannot use potentially uninitialized object 'following_token' of type 'int'}}
      first_encounter = true;
      match (mut iter.next()) {
        .some(temp) => void(following_token = *temp), void(first_encounter = false),
                       std2::println("{} followed by {}", token, following_token);
        _ => std2::println("{} is last", token);
      };
    }
  }
}

void guarded_match(int value, bool condition) safe {
  int y; // expected-note {{'y' declared here}}
  match (value) {
    0 => void(y = 1);
    _ if condition => void(0);
    _ => void(y = 2);
  };
  int _z = y; // expected-error {{cannot use potentially uninitialized object 'y' of type 'int'}}
}
