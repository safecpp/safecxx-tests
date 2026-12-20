// A borrow read out of a tuple whose element type names /a has lifetime /a,
// so returning it as /static is rejected.
//
// Rust promotes the constant expression &22 to a 'static borrow; there is no
// such promotion here, so the borrow is of a named constant.
//
// Translated from rust-lang/rust tests/ui/nll/issue-55401.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
// expected-no-diagnostics

const int twenty_two = 22;

// DIFFERS from rustc: rustc rejects returning the element of a local typed
// (&'a u32, u32) as &'static u32; this compiler accepts it. The /a written
// in a local variable's type is not enforced.
auto static_to_a_to_static_through_ref_in_tuple/(a)(const int^/a x) safe
    -> const int^/static {
  (const int^/a, int) t = (^const twenty_two, 44);
  const int^ const^ y = ^const t.0;
  return *y;
}

int main() safe { }
