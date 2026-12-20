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

// The assignment to wrapper drops the old wrapper, which still borrows base.
// rustc reports only the first error: the second, borrowing base again while
// the old wrapper holds it, is rustc's too once the first is fixed.
void drop_in_loop() safe {
  bool base = true;
  WrapperWithDrop wrapper { ^base }; // expected-note 2 {{mutable borrow of 'base' created here}}
  while (true) {
    base = false; // expected-error {{cannot write to 'base' while it is mutably borrowed}}
    wrapper = WrapperWithDrop { ^base }; // expected-error {{cannot mutably borrow 'base' while it is mutably borrowed}} \
                                         // expected-note 2 {{borrow later used here, through 'wrapper'}}
  }
}

int main() safe { }
