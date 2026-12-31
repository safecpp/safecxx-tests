// A function over a slice gives the same answer in a constant expression and
// when it runs, and a constant made with one is usable by the program.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -O1 %s -lstdc++ -o %t
// RUN: %t | FileCheck %s
// CHECK: 6 6 22 22 8 8
// CHECK-NEXT: 6 11 6 7 6
// RUN: %safecxx -std=c++20 -S -emit-llvm %s -o - | FileCheck --check-prefix=IR %s
// The constants are in the program's data: no code makes them.
// IR-DAG: @{{.*}}held = internal constant %struct.holder { { ptr, i64 } { ptr @{{.*}}digits, i64 3 }, i32 7 }
// IR-DAG: @{{.*}}at_start = internal global { ptr, i64 } { ptr @{{.*}}digits, i64 3 }

#feature on safety
#include <std2.h>
#include <cstdio>

constexpr int sum(const [char; dyn]^ s) safe {
  int t = 0;
  for (std::size_t i = 0; i < (*s)~length; ++i) t += s[i] - '0';
  return t;
}
constexpr int from_pointer(const char* p, std::size_t n) {
  return sum(std2::slice_from_raw_parts(p, n));
}
constexpr int fill() safe {
  [int; 4] a{};
  {
    [int; dyn]^ s = ^a;
    for (std::size_t i = 0; i < (*s)~length; ++i) s[i] = static_cast<int>(i) * 2;
  }
  return a[1] + a[3];
}

constexpr [char; 3] digits = {'1', '2', '3'};
constexpr char text[] = "4567";
constexpr int c1 = sum(^const digits);
constexpr int c2 = from_pointer(text, 4);
constexpr int c3 = fill();

constexpr const [char; dyn]^ kept = ^const digits;
constexpr const [char; dyn]^ part = std2::slice_from_raw_parts(text + 1, 2);
struct holder { const [char; dyn]^/static s; int tag; };
constexpr holder held{^const digits, 7};
static const [char; dyn]^ at_start = ^const digits;

int main(int argc, char** argv) {
  // Not constants: argc is not known to the compiler.
  std::size_t n = static_cast<std::size_t>(argc) + 3;
  int r1 = sum(^const digits);
  int r2 = from_pointer(text, n);
  int r3 = fill();
  std::printf("%d %d %d %d %d %d\n", c1, r1, c2, r2, c3, r3);
  std::printf("%d %d %d %d %d\n", sum(kept), sum(part), sum(held.s), held.tag,
              sum(at_start));
}
