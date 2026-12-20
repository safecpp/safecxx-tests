// Passing a /a borrow where an invariant /tcx is expected requires /a to
// outlive /tcx, which the function does not declare.
//
// Rust's *mut &'tcx () field, which makes FnCtxt invariant over 'tcx, is an
// unsafe-qualified raw pointer member. Rust promotes &() to a 'static borrow;
// here the () is a named constant.
//
// Translated from rust-lang/rust tests/ui/nll/issue-67007-escaping-data.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-unsafe-type
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

const () unit = (,);

// Covariant over a, invariant over tcx
struct FnCtxt/(a, tcx where tcx : a) {
  const ()^/a first;
  const ()^/tcx* unsafe second;

  void use_it(const self^, const ()^/tcx x) safe { }
};

struct Consumer/(tcx) {
  const ()^/tcx first;

  void bad_method/(a)(const self^, const FnCtxt/a/tcx^ fcx) safe {
    const ()^ other = self.use_fcx(fcx); // expected-error {{lifetime may not live long enough: /a must outlive /tcx}}
    fcx.use_it(other);
  }

  auto use_fcx/(a)(const self^, const FnCtxt/a/tcx^ x) safe -> const ()^/a {
    return ^const unit;
  }
};

int main() safe { }
