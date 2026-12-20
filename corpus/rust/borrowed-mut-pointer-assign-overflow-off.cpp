// Assigning through a mutable borrow stored in a struct is rejected while a
// reborrow of it, made through a borrow of the struct, is still live.
//
// Rust reports two errors on the marked line (a use and an assignment of
// *y.pointer); this compiler reports the read once. The source's
// -C overflow-checks=off flag has no counterpart.
//
// Translated from rust-lang/rust tests/ui/borrowck/borrowed-mut-pointer-assign-overflow-off.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct S/(a) {
  int^/a pointer;
};

auto copy_borrowed_ptr/(a)(S/a ^/a p) safe -> S/a {
  return S { ^*p->pointer };
}

int main() safe {
  int x = 1;
  {
    S y { ^x };
    S z = copy_borrowed_ptr(^y); // expected-note {{mutable borrow of 'y' created here}}
    *y.pointer += 1;             // expected-error {{cannot read '*y.pointer' while it is mutably borrowed}}
    *z.pointer += 1;             // expected-note {{borrow later used here, through 'z'}}
  }
}
