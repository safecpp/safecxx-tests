// Passing a mutable borrow of a slice to a function that ties the borrow's
// lifetime to the lifetime of borrows stored in its elements, inside a loop,
// is rejected: the first call keeps the slice borrowed for good.
//
// PathBuf becomes std2::string and as_path its string_view. The unused
// generic result type C of test2 is dropped (the result is
// expected<int, string>), and "test2(...)?" becomes a match that returns the
// error. test3 is a template, which is checked when it is instantiated, so
// main instantiates it.
//
// Translated from rust-lang/rust tests/ui/borrowck/wrong-loop-explain-borrow-error-issue-164169.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-mut, safecxx-slice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using Test = std2::optional<(std2::string, std2::vector<uint8_t>)>;

template<class P>
auto test2/(a)([std2::optional<(P, std2::vector<uint8_t>^/a)>; dyn]^/a disks) safe
    -> std2::expected<int, std2::string>;

std2::expected<(), std2::string> test1(std2::vector<Test>^ backend) safe {
  std2::vector<std2::optional<(std2::string_view, std2::vector<uint8_t>^)>> backend2 {};
  for (Test^ b : backend) {
    mut backend2.push_back(match(*b) -> std2::optional<(std2::string_view, std2::vector<uint8_t>^)> {
      .none => .none;
      .some([^file, ^bytes]) => .some((file->str(), bytes));
    });
  }

  for (;;) {
    match(test2(mut backend2.slice())) { // expected-error {{cannot mutably borrow 'backend2' while it is mutably borrowed}} \
                                         // expected-note {{mutable borrow of 'backend2' created here}} \
                                         // expected-note {{borrow later used here}}
      .ok(_) => void();
      .err(e) => return .err(rel e);
    };
  }
}

template<class P>
auto test2/(a)([std2::optional<(P, std2::vector<uint8_t>^/a)>; dyn]^/a disks) safe
    -> std2::expected<int, std2::string> {
  std2::panic("not yet implemented");
}

template<class P>
auto test3/(a)([std2::optional<(P, std2::vector<uint8_t>^/a)>; dyn]^/a disks) safe
    -> std2::expected<int, std2::string> {
  for (;;) {
    match(test2(disks)) { // expected-error {{cannot mutably borrow '*disks' while it is mutably borrowed}} \
                          // expected-note {{mutable borrow of '*disks' created here}} \
                          // expected-note {{borrow later used here}}
      .ok(_) => void();
      .err(e) => return .err(rel e);
    };
  }
}

int main() safe {
  std2::vector<std2::optional<(int, std2::vector<uint8_t>^)>> disks {};
  auto _ = test3(mut disks.slice()); // expected-note {{in instantiation of function template specialization 'test3<int>' requested here}}
}
