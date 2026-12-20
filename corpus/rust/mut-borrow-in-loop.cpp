// Passing a mutable borrow with the struct's lifetime to a function pointer
// of the struct, in a loop, keeps the referent borrowed across iterations.
//
// FuncWrapper is a template, which is checked when it is instantiated, so
// it is instantiated explicitly for int.
//
// Translated from rust-lang/rust tests/ui/borrowck/mut-borrow-in-loop.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety
#include <std2.h>

template<class T>
struct FuncWrapper/(a where T : a) {
  void (*func)(T^/a) safe;

  // DIFFERS from rustc: rustc rejects the second iteration's call, because
  // passing arg to a parameter of type &'a mut T reborrows *arg for all of
  // 'a; this compiler accepts it: an argument passed to a parameter whose
  // type names the class's lifetime /a (through a function pointer member,
  // or a static member function) is not required to outlive /a.
  void in_loop(self, T^/a arg) safe {
    for (;;) {
      (self.func)(arg);
    }
  }

  // DIFFERS from rustc: as in_loop.
  void in_while(self, T^/a arg) safe {
    while (true) {
      (self.func)(arg);
    }
  }

  // DIFFERS from rustc: as in_loop.
  void in_for(self, T^/a arg) safe {
    std2::vector<()> v {};
    for (const ()^ _ : v.iter()) {
      (self.func)(arg);
    }
  }
};

template struct FuncWrapper<int>;

int main() safe { }
