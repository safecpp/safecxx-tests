// Mutating a map's value reached through a shared lookup is rejected.
//
// std2's unordered_map has no operator[]; Rust's Index (a shared lookup
// that panics when the key is missing) becomes get(key).or_panic(), which
// yields a const borrow. The key type &str becomes string_view.
//
// Translated from rust-lang/rust tests/ui/borrowck/index-mut-help.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// The errors name std2::string, which the std2 module prints as
// std2::basic_string<char>: Clang leaves preferred_name out of modules.
// REQUIRES: safecxx-borrow, safecxx-mut, safecxx-std2, std2-header
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

int main() safe {
  std2::unordered_map<std2::string_view, std2::string> map {};
  mut map.insert("peter", std2::string("23"));

  mut map.get(std2::string_view("peter")).or_panic()->clear(); // expected-error {{cannot initialize a parameter of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
  *map.get(std2::string_view("peter")).or_panic() = std2::string("0"); // expected-error {{no viable overloaded '='}}
  std2::string^ _ = ^*map.get(std2::string_view("peter")).or_panic(); // expected-error {{cannot initialize a variable of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
}

// expected-note@*:* {{passing argument to parameter 'self' here}}
// expected-note@*:* {{candidate function (the implicit copy assignment operator) not viable: 'this' argument has type 'const std2::string'}}
// expected-note@*:* {{candidate function not viable: no known conversion from 'const std2::string' to 'std2::string ^' for object argument}}
