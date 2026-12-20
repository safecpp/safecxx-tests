// Popping from a heap while a guard holding a mutable borrow of it (with a
// destructor) is alive in the match scrutinee is rejected.
//
// std2 has no BinaryHeap: a minimal one is defined here, with a PeekMut
// guard that has a destructor, as Rust's does.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-85581.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-choice, safecxx-lifetime, safecxx-mut, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct PeekMut/(a) {
  std2::vector<int>^/a data;
  ~PeekMut() safe { }
};

struct BinaryHeap {
  std2::vector<int> data;

  auto peek_mut/(a)(self^/a) safe -> std2::optional<PeekMut/a> {
    if (self->data.empty()) return .none;
    return .some(PeekMut { ^self->data });
  }
  std2::optional<int> pop(self^) safe { return mut self->data.pop_back(); }
};

void foo(BinaryHeap^ heap) safe {
  match(mut heap.peek_mut()) { // expected-note {{mutable borrow of '*heap' created here}} \
                               // expected-note {{borrow later used here}}
    .some(_) => void(mut heap.pop()); // expected-error {{cannot mutably borrow '*heap' while it is mutably borrowed}}
    .none => void();
  };
}

int main() safe { }
