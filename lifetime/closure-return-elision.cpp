// A closure that holds borrows has a lifetime, so a function returning one
// needs a lifetime to give it, as Rust rejects returning a closure that
// borrows a local.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

auto leak_local() safe {
  int y = 1;
  const int^ p = ^const y;
  return [p]() safe { return *p; }; // expected-error {{cannot infer the lifetime of the return type}}
}

// A closure without borrows has no lifetime.
auto no_borrows() safe {
  int y = 1;
  return [y]() safe { return y; };
}
