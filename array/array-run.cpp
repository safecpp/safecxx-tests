// Runs Safe C++ arrays '[T; N]': passing and returning by value (copies),
// assignment, element writes, nested arrays, arrays of class type with
// destructors, and arrays in tuples and aggregate patterns.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -g %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -o - %s | FileCheck %s

#feature on safety

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

// CHECK: define {{.*}} @_Z7reverse15__safecxx_arrayIiLm3EE(
[int; 3] reverse([int; 3] a) {
  [int; 3] r = a;
  mut r[0] = a[2];
  mut r[2] = a[0];
  return r;
}

static int destroyed = 0;
struct Counted {
  int v;
  ~Counted() { ++destroyed; }
};

int main() {
  [int; 3] a {1, 2, 3};
  [int; 3] r = reverse(a);
  check(r[0] == 3 && r[1] == 2 && r[2] == 1);
  check(a[0] == 1); // the argument was a copy

  [int; 3] b = {};
  b = r;
  check(b[0] == 3);

  [[int; 2]; 2] grid = {1, 2, 3, 4};
  [[maybe_unused]] [int; 1] one = {1};
  mut grid[1][1] = 40;
  check(grid[0][1] == 2 && grid[1][1] == 40);

  for (unsigned long i = 0; i < 3; ++i)
    mut b[i] = (int)i * 10;
  check(b[2] == 20);

  {
    [Counted; 3] cs {Counted{1}, Counted{2}, Counted{3}};
    check(cs[1].v == 2);
  }
  check(destroyed == 3);

  (int, [char; 2]) t = (5, [char; 2]{'x', 'y'});
  check(t.1[1] == 'y');

  int got = match(a) { [x, _, z] => x + z; };
  check(got == 4);
  return 0;
}
