// Translated from rust-lang/rust
// library/alloctests/tests/collections/binary_heap.rs at commit 7814736. The
// original is licensed under MIT or Apache-2.0; this translation is under
// the same terms.
//
// 5 of the file's 34 tests are translated here and 1 in
// binary_heap.panic.cpp. Not translated:
//   - std2::priority_queue has no such function (22): iteration, into_iter
//     and its sorted form, drain and drain_sorted, into_vec and
//     into_sorted_vec, pop_if, peek_mut, append, extend, retain.
//   - tests of unwinding and of leaking a guard (4), of iterator traits
//     (ExactSizeIterator, TrustedLen: 2), and of lifetime variance (1).
// BinaryHeap::from(vec) and collect() are a loop of push, since
// std2::priority_queue has no constructor from a vector; peek is top. The
// original's Box<i32> elements in test_push_unique are a counted element
// type here.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "../unit/Inputs/check.h"

#feature on safety

std2::priority_queue<int> heap_from(std2::vector<int> data) safe {
  std2::priority_queue<int> heap { };
  for (int x : rel data) mut heap.push(x);
  return rel heap;
}

void test_peek_and_pop() safe {
  std2::vector<int> data { 2, 4, 6, 2, 1, 8, 10, 3, 5, 7, 0, 9, 1 };
  std2::vector<int> sorted = cpy data;
  std2::sort(mut sorted.slice());
  std2::priority_queue<int> heap = heap_from(rel data);
  while (!heap.empty()) {
    CHECK_EQ(*heap.top(), *sorted.back());
    CHECK_EQ(mut heap.pop().or_panic(), mut sorted.pop_back().or_panic());
  }
}

void test_push() safe {
  std2::priority_queue<int> heap = heap_from(std2::vector<int> { 2, 4, 9 });
  CHECK_EQ(heap.size(), 3u);
  CHECK(*heap.top() == 9);
  mut heap.push(11);
  CHECK_EQ(heap.size(), 4u);
  CHECK(*heap.top() == 11);
  mut heap.push(5);
  CHECK_EQ(heap.size(), 5u);
  CHECK(*heap.top() == 11);
  mut heap.push(27);
  CHECK_EQ(heap.size(), 6u);
  CHECK(*heap.top() == 27);
  mut heap.push(3);
  CHECK_EQ(heap.size(), 7u);
  CHECK(*heap.top() == 27);
  mut heap.push(103);
  CHECK_EQ(heap.size(), 8u);
  CHECK(*heap.top() == 103);
}

void test_push_unique() safe {
  {
    std2::priority_queue<unit::counted> heap { };
    mut heap.push(unit::counted(2));
    mut heap.push(unit::counted(4));
    mut heap.push(unit::counted(9));
    CHECK_EQ(heap.size(), 3u);
    CHECK(heap.top().value == 9);
    mut heap.push(unit::counted(11));
    CHECK_EQ(heap.size(), 4u);
    CHECK(heap.top().value == 11);
    mut heap.push(unit::counted(5));
    CHECK_EQ(heap.size(), 5u);
    CHECK(heap.top().value == 11);
    mut heap.push(unit::counted(27));
    CHECK_EQ(heap.size(), 6u);
    CHECK(heap.top().value == 27);
    mut heap.push(unit::counted(3));
    CHECK_EQ(heap.size(), 7u);
    CHECK(heap.top().value == 27);
    mut heap.push(unit::counted(103));
    CHECK_EQ(heap.size(), 8u);
    CHECK(heap.top().value == 103);
    CHECK_EQ(unit::live(), 8);
  }
  CHECK_EQ(unit::live(), 0);
}

void test_empty_pop() safe {
  std2::priority_queue<int> heap { };
  CHECK(mut heap.pop().is_none());
}

void test_from_iter() safe {
  std2::vector<int> xs { 9, 8, 7, 6, 5, 4, 3, 2, 1 };

  // xs.iter().rev().cloned().collect()
  std2::priority_queue<int> q { };
  for (std::size_t i = xs.size(); i > 0; --i) mut q.push(xs[i - 1]);

  for (const int^ x : xs) CHECK_EQ(mut q.pop().or_panic(), *x);
}

int main() safe {
  test_peek_and_pop();
  test_push();
  test_push_unique();
  test_empty_pop();
  test_from_iter();
  CHECK_EQ(unit::live(), 0);
  return 0;
}
