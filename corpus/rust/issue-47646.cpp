// A guard that holds a mutable borrow of a heap and runs code when dropped
// keeps the heap borrowed until the end of the match, so reading the heap
// in an arm is rejected.
//
// std2 has no BinaryHeap: a minimal one is defined here, with a PeekMut
// guard that has a destructor, as Rust's does (without the destructor the
// program would be accepted, by rustc too). println!("{:?}", heap) becomes
// a read of the heap's size. The unit element of the tuple becomes 0.
//
// Translated from rust-lang/rust tests/ui/borrowck/issue-47646.rs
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

  static BinaryHeap new_() safe { return BinaryHeap { std2::vector<int>() }; }
  auto peek_mut/(a)(self^/a) safe -> std2::optional<PeekMut/a> {
    if (self->data.empty()) return .none;
    return .some(PeekMut { ^self->data });
  }
  size_t size(const self^) safe { return self->data.size(); }
};

int main() safe {
  BinaryHeap heap = BinaryHeap::new_();
  std2::optional<PeekMut> borrow = mut heap.peek_mut(); // expected-note {{mutable borrow of 'heap' created here}}

  match((rel borrow, 0)) { // expected-note {{borrow later used here}}
    [.some(_), _] => void(std2::println(heap.size())); // expected-error {{cannot borrow 'heap' while it is mutably borrowed}}
    _ => void();
  };
}
