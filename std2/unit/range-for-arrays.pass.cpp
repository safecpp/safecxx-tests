// An array [T; N] is the range of a ranged-for in each form: through a
// shared borrow (shared borrows of the elements), through a mutable borrow
// (mutable borrows), and by value (the elements, relocated out of the array
// in order). A loop stopped early drops the elements it didn't yield, which
// the counts and the sanitizers check.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: %t

#include "Inputs/check.h"

#feature on safety

using unit::counted;
using unit::live;

int main() safe {
  // Shared, mutable and by value over an array of int.
  [int; 3] a { 1, 2, 3 };
  int sum = 0;
  for (const int^ x : ^const a) sum += *x;
  CHECK(sum == 6);
  for (int^ x : ^a) *x *= 10;
  sum = 0;
  for (int x : a) sum += x;
  CHECK(sum == 60);
  // An array of int is trivially copyable: the loop copied it.
  CHECK(a[0] == 10);

  // By value over owned elements: each is relocated out once.
  {
    [counted; 3] c { counted(1), counted(2), counted(3) };
    CHECK(live() == 3);
    int seen = 0;
    for (counted e : rel c) {
      seen += e.value;
    }
    CHECK(seen == 6);
    CHECK(live() == 0);
  }

  // Stopped early: the rest are dropped with the iterator.
  {
    [counted; 3] c { counted(1), counted(2), counted(3) };
    for (counted e : rel c) {
      CHECK(e.value == 1);
      break;
    }
    CHECK(live() == 0);
  }

  // Mutable borrows of owned elements, then shared ones.
  {
    [counted; 2] c { counted(1), counted(2) };
    for (counted^ e : ^c) e->value += 1;
    int seen = 0;
    for (const counted^ e : ^const c) seen += e->value;
    CHECK(seen == 5);
  }
  CHECK(live() == 0);

  // A nested array: the elements are arrays.
  [[int; 2]; 2] grid { 1, 2, 3, 4 };
  sum = 0;
  for (const [int; 2]^ row : ^const grid)
    for (const int^ x : row) sum += *x;
  CHECK(sum == 10);
  return 0;
}
