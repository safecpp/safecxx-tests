// A struct that stores a borrow of an inner-block local through a borrow of
// an outer variable is rejected, since the outer variable is used after the
// block.
//
// Rust's closure.invoke(), which consumes closure, becomes
// (rel closure).invoke().
//
// Translated from rust-lang/rust tests/ui/nll/capture-ref-in-struct.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-rel
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct SomeStruct/(a, b where b : a) {
  const int^/b ^/a p;
  const int^/b y;

  void invoke(self) safe {
    *self.p = self.y;
  }
};

void deref(const int^) safe {}

void test() safe {
  int x = 44;
  const int^ p = ^const x;

  {
    int y = 22;

    SomeStruct closure {
      ^p,
      ^const y, // expected-note {{shared borrow of 'y' created here}}
    };

    (rel closure).invoke();
  } // expected-error {{'y' goes out of scope while it is still borrowed}}

  deref(p); // expected-note {{borrow later used here, through 'p'}}
}

int main() safe {}
