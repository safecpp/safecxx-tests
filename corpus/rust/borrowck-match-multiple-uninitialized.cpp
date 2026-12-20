// Reading a variable in the one match arm that doesn't assign it is
// rejected.
//
// Rust's "&str" becomes a borrowed slice of char: std2's string views have
// no default constructor, so they can't be declared uninitialized.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-match-multiple-uninitialized.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

choice Status {
  Active,
  Inactive,
  Pending,
};

int main() safe {
  const [char; dyn]^ message; // expected-note {{'message' declared here}}
  Status current_status = Status::Pending();
  match(current_status) {
    .Active => void(message = "System is live.");
    .Inactive => void(message = "System is down.");
    .Pending => std2::println(message); // expected-error {{cannot use uninitialized object 'message' of type 'const [char; dyn] ^'}}
  };
}
