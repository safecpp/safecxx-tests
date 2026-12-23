// Calling a mutating member function through a shared borrow of a map
// value or a vector element is rejected.
//
// std2's map and unordered_map have no operator[]; Rust's &map[&0] becomes
// get(0).or_panic(), which yields a const borrow. push_str becomes append.
//
// Translated from rust-lang/rust tests/ui/borrowck/suggestions/overloaded-index-not-mut-but-should-be-mut.rs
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
  {
    std2::map<int, std2::string> map {};
    mut map.insert(0, std2::string("string"));

    const std2::string^ string = map.get(0).or_panic();
    mut string->append("test"); // expected-error {{cannot initialize a parameter of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
  }

  {
    std2::unordered_map<int, std2::string> map {};
    mut map.insert(0, std2::string("string"));

    const std2::string^ string = map.get(0).or_panic();
    mut string->append("test"); // expected-error {{cannot initialize a parameter of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
  }

  std2::vector<std2::string> vec {};
  mut vec.push_back(std2::string());
  mut vec.push_back(std2::string());
  const std2::string^ string = ^const vec[0];
  mut string->append("test"); // expected-error {{cannot initialize a parameter of type 'std2::string ^' with an rvalue of type 'const std2::string ^'}}
}

// expected-note@*:* 3 {{passing argument to parameter 'self' here}}
