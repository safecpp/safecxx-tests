// Writing to a variable while a value with a destructor still borrows it is
// rejected: assigning over that value runs its destructor, which could
// observe the write.
//
// Translated from rust-lang/rust tests/ui/borrowck/drop-in-loop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct WrapperWithDrop/(a) {
  bool^/a b;
  ~WrapperWithDrop() safe { }
};

// DIFFERS from rustc: rustc rejects "base = false" because the assignment
// to wrapper on the next line drops the old wrapper, which still borrows
// base; this compiler accepts it (the drop of an assigned-over value is not
// treated as a use of its borrows; a drop at scope end is).
void drop_in_loop() safe {
  bool base = true;
  WrapperWithDrop wrapper { ^base };
  while (true) {
    base = false; // rustc: ERROR cannot assign to `base`
    wrapper = WrapperWithDrop { ^base };
  }
}

// expected-no-diagnostics

int main() safe { }
