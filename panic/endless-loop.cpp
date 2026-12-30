// A loop in a safe function that never ends, and does nothing else, runs
// forever. C++ lets the compiler assume that such a loop ends, and with it
// that its exit condition holds after it, which removed the bounds check of a
// subscript that follows. In a function that isn't safe the C++ rule stays, as
// it does with -ffinite-loops.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -ffinite-loops -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s --check-prefix=FINITE

#feature on safety

// CHECK-LABEL: define {{.*}} @pick(
// CHECK-NOT: @llvm.assume
// CHECK: [[LOOP:while.cond.*]]:
// CHECK-NEXT: br label %[[LOOP]]
// CHECK: }
// FINITE-LABEL: define {{.*}} @pick(
// FINITE-NOT: br label
// FINITE: ret i32
extern "C" int pick(const [int; 8]^ a, unsigned i) safe {
  unsigned j = i;
  while (j >= 8)
    j += 0u * i;
  return a[j];
}

// Also when the function is inlined into one that isn't safe.
// CHECK-LABEL: define {{.*}} @inlined(
// CHECK-NOT: @llvm.assume
// CHECK: [[LOOP:while.cond.*]]:
// CHECK-NEXT: br label %[[LOOP]]
// CHECK: }
extern "C" int inlined(const [int; 8]^ a, unsigned i) { return pick(a, i); }

// CHECK-LABEL: define {{.*}} @do_loop(
// CHECK: br
// CHECK: }
extern "C" void do_loop(unsigned x) safe {
  do x = x % 2 ? 3 * x + 1 : x / 2;
  while (x != 1);
}

// CHECK-LABEL: define {{.*}} @for_loop(
// CHECK: br
// CHECK: }
extern "C" void for_loop(unsigned x) safe {
  for (; x != 1; x = x % 2 ? 3 * x + 1 : x / 2) { }
}

// CHECK-LABEL: define {{.*}} @not_safe(
// CHECK-NEXT: entry:
// CHECK-NEXT: ret void
extern "C" void not_safe(unsigned x) {
  while (x != 1) x = x % 2 ? 3 * x + 1 : x / 2;
}
