// Lifetimes written in a closure's signature are enforced in its body,
// whether they name the enclosing function's lifetime or the closure's own
// elided parameter lifetime.
//
// Rust's closure expressions, not bound to a variable, are bound to c here.
// The fn(&'static i32) parameter is a pointer to a safe function.
//
// Translated from rust-lang/rust tests/ui/nll/user-annotations/closure-substs.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void foo/(a)() safe {
  // Here x is free in the closure sig:
  auto c = [](const int^/a x) safe -> const int^/static {
    return x; // expected-error {{lifetime may not live long enough: /a must outlive /static}}
  };
}

void foo1() safe {
  // Here x is bound in the closure sig:
  auto c = [](const int^ x) safe -> const int^/static {
    return x; // expected-error {{lifetime may not live long enough: the lifetime of 'x' must outlive /static}}
  };
}

void bar/(a)() safe {
  // Here x is free in the closure sig:
  auto c = [](const int^/a x, void (*b)(const int^/static) safe) safe {
    b(x); // expected-error {{lifetime may not live long enough: /a must outlive /static}}
  };
}

void bar1() safe {
  // Here x is bound in the closure sig:
  auto c = [](const int^ x, void (*b)(const int^/static) safe) safe {
    b(x); // expected-error {{lifetime may not live long enough: the lifetime of 'x' must outlive /static}}
  };
}

int main() safe { }
