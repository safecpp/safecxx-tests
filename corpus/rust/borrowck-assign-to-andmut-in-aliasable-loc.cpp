// Writing through a mutable borrow held in a struct is rejected when the
// struct is reached through a shared borrow.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowck-assign-to-andmut-in-aliasable-loc.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S/(a) {
  int^/a pointer;
};

void a(const S^ s) safe {
  *s->pointer += 1; // expected-error {{cannot write to '*s->pointer': it is reached through a shared borrow}}
}

void b(S^ s) safe {
  *s->pointer += 1;
}

void c(S^ const^ s) safe {
  *(*s)->pointer += 1; // expected-error {{cannot write to '*(*s)->pointer': it is reached through a shared borrow}}
}

int main() safe {}
