// A loop variable moved inside an inner loop, whose continue goes on with
// the inner loop rather than the outer one, is used after the move.
//
// The inner loop over &bars indexes bars: iterating a vector of string_view
// with iter() does not compile (std2's slice_iterator over an element type
// that carries a lifetime).
//
// Translated from rust-lang/rust tests/ui/moves/nested-loop-moved-value-wrong-continue.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void foo() safe {
  std2::vector<std2::string> foos{};
  mut foos.push_back(std2::string());
  std2::vector<std2::string_view> bars{};
  mut bars.push_back(std2::string_view(""));
  std2::vector<std2::string> baz{};
  std2::vector<std2::string> qux{};
  for (std2::string foo : rel foos) { for (size_t i = 0; i < bars.size(); ++i) { if (foo.str() == bars[i]) {
        mut baz.push_back(rel foo); // expected-note {{'foo' relocated here}}
        continue;
    } }
    mut qux.push_back(rel foo); // expected-error {{cannot use 'foo' of type 'std2::string' (aka 'basic_string<char>') after it may have been relocated}}
  }
}

int main() safe {
  std2::vector<std2::string> foos{};
  mut foos.push_back(std2::string());
  std2::vector<std2::string_view> bars{};
  mut bars.push_back(std2::string_view(""));
  std2::vector<std2::string> baz{};
  std2::vector<std2::string> qux{};
  for (std2::string foo : rel foos) {
    for (size_t i = 0; i < bars.size(); ++i) {
      if (foo.str() == bars[i]) {
        mut baz.push_back(rel foo); // expected-note {{'foo' relocated here}}
        continue;
      }
    }
    mut qux.push_back(rel foo); // expected-error {{cannot use 'foo' of type 'std2::string' (aka 'basic_string<char>') after it may have been relocated}}
  }
}
