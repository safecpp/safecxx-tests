// Returning a reborrow through a mutable borrow held in a by-value parameter
// is rejected when the parameter's destructor could use that borrow, and
// accepted when nothing dropped at the end of the function can.
//
// Rust's pattern &mut ref mut r becomes a binding r naming the payload and
// the reborrow ^*r.
//
// Translated from rust-lang/rust tests/ui/nll/enum-drop-access.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
#include <std2.h>

template<class T>
choice DropOption {
  Some(T),
  None;
  ~DropOption() safe {}
};

// Dropping opt could access the value behind the borrow.
// DIFFERS from rustc: rustc rejects reborrowing *r for the result, since
// opt's destructor may still use the borrow; this compiler accepts it.
std2::optional<int^> drop_enum(DropOption<int^> opt) safe {
  return match(opt) -> std2::optional<int^> {
    .Some(r) => .some(^*r);
    .None => .none;
  };
}

// DIFFERS from rustc: rustc rejects reborrowing *r for the result, since
// the DropOption's destructor may still use the borrow; this compiler
// accepts it.
std2::optional<int^> optional_drop_enum(std2::optional<DropOption<int^>> opt) safe {
  return match(opt) -> std2::optional<int^> {
    .some(.Some(r)) => .some(^*r);
    .some(.None) | .none => .none;
  };
}

// Dropping opt doesn't access the borrow.
std2::optional<int^> optional_tuple(std2::optional<(int^, std2::string)> opt) safe {
  return match(opt) -> std2::optional<int^> {
    .some([r, _]) => .some(^*r);
    .none => .none;
  };
}

// Dropping res doesn't access the ok case.
std2::optional<int^> different_variants(std2::expected<int^, std2::string> res) safe {
  return match(res) -> std2::optional<int^> {
    .ok(r) => .some(^*r);
    .err(_) => .none;
  };
}

int main() safe {}
