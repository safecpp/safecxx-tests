// Code generation of the Safe C++ runtime checks: subscripts of arrays of
// known bound (builtin, '[T; N]', nested) and of slices are bounds-checked,
// and integer division and remainder are checked for a zero divisor and for
// signed overflow. A failed check calls __safecxx_panic with a message naming
// the location, the function and the problem. 'a[i; unsafe]' and
// -fsafecxx-no-panic omit the checks.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fno-exceptions -fsafecxx-no-panic -S -emit-llvm -fno-discard-value-names -o - %s | FileCheck %s --check-prefix=NOPANIC

// NOPANIC-NOT: safecxx.panic
// NOPANIC-NOT: __safecxx_panic

#feature on safety

using size_t = decltype(sizeof 0);
struct S { int a[3]; };

// The messages: "file:line:column", the function, the problem.
// CHECK-DAG: @.safecxx.panic{{.*}} = {{.*}}c"{{.*}}panic-codegen.cpp:[[LEGACY:[0-9]+]]:16\0Aint legacy(size_t)\0Asubscript is out-of-range of type int[4]\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint member(S, size_t)\0Asubscript is out-of-range of type int[3]\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint nested(size_t, size_t)\0Asubscript is out-of-range of type int[2][3]\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint safe_arr([int; 4], size_t) safe\0Asubscript is out-of-range of type [int; 4]\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint slice(const [int; dyn] ^, size_t) safe\0Asubscript is out-of-range of type const [int; dyn]\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint div(int, int) safe\0Acannot divide integer type int by 0\0A\00"
// CHECK-DAG: c"{{.*}}\0Aint div(int, int) safe\0Acannot divide int -2147483648 by -1\0A\00"
// CHECK-DAG: c"{{.*}}\0Along rem(long, long)\0Acannot divide long -9223372036854775808 by -1\0A\00"
// CHECK-DAG: c"{{.*}}\0Aunsigned int udiv(unsigned int, unsigned int)\0Acannot divide integer type unsigned int by 0\0A\00"

// CHECK-LABEL: define {{.*}} @_Z6legacym(
// CHECK: %safecxx.inbounds = icmp ult i64 %{{.*}}, 4
// CHECK: br i1 %safecxx.inbounds, label %safecxx.cont, label %safecxx.panic, !prof
// CHECK: safecxx.panic:
// CHECK-NEXT: call void @__safecxx_panic(ptr @.safecxx.panic{{.*}})
// CHECK-NEXT: unreachable
int legacy(size_t i) {
  int array[4] {1, 2, 3, 4};
  return array[i];
}

// The panic routine follows the first function that needs it.
// CHECK: define linkonce_odr hidden void @__safecxx_panic(ptr %0) #[[PANIC:[0-9]+]] comdat
// CHECK: %[[STREAM:.*]] = load ptr, ptr @stderr
// CHECK: call i32 @fputs(ptr %0, ptr %[[STREAM]])
// CHECK: call i32 @fflush(ptr %[[STREAM]])
// CHECK: call void @abort()
// CHECK-NEXT: unreachable

// A negative index is out of range.
// CHECK-LABEL: define {{.*}} @_Z10signed_idxi(
// CHECK: %[[WIDE:.*]] = sext i32 %{{.*}} to i64
// CHECK: icmp ult i64 %[[WIDE]], 4
int signed_idx(int i) safe {
  int array[4] {1, 2, 3, 4};
  return array[i];
}

// CHECK-LABEL: define {{.*}} @_Z6member1Sm(
// CHECK: icmp ult i64 %{{.*}}, 3
int member(S s, size_t i) { return s.a[i]; }

// CHECK-LABEL: define {{.*}} @_Z6nestedmm(
// CHECK: icmp ult i64 %{{.*}}, 2
// CHECK: icmp ult i64 %{{.*}}, 3
int nested(size_t i, size_t j) {
  int m[2][3] {};
  return m[i][j];
}

// CHECK-LABEL: define {{.*}} @_Z8reversedm(
// CHECK: icmp ult i64 %{{.*}}, 4
int reversed(size_t i) {
  int array[4] {1, 2, 3, 4};
  return i[array];
}

// CHECK-LABEL: define {{.*}} @_Z8safe_arr15__safecxx_arrayIiLm4EEm(
// CHECK: icmp ult i64 %{{.*}}, 4
int safe_arr([int; 4] a, size_t i) safe { return a[i]; }

// CHECK-LABEL: define {{.*}} @_Z5sliceU6borrowKu15__safecxx_sliceIiEm(
// CHECK: %slice.inbounds = icmp ult i64 %{{.*}}, %slice.len
// CHECK: br i1 %slice.inbounds, label %safecxx.cont, label %safecxx.panic
int slice(const [int; dyn]^ s, size_t i) safe { return s[i]; }

// A constant index in range needs no check.
// CHECK-LABEL: define {{.*}} @_Z9const_idxv(
// CHECK-NOT: safecxx.panic
// CHECK: ret i32
int const_idx() {
  int array[4] {1, 2, 3, 4};
  return array[3];
}

// Unchecked subscripts.
// CHECK-LABEL: define {{.*}} @_Z9uncheckedU6borrowKu15__safecxx_sliceIiEm(
// CHECK-NOT: safecxx.panic
// CHECK: ret i32
int unchecked(const [int; dyn]^ s, size_t i) safe { return s[i; unsafe]; }

// CHECK-LABEL: define {{.*}} @_Z13unchecked_arr15__safecxx_arrayIiLm4EEm(
// CHECK-NOT: safecxx.panic
// CHECK: ret i32
int unchecked_arr([int; 4] a, size_t i) safe { return a[i; unsafe]; }

// A pointer has no bound to check.
// CHECK-LABEL: define {{.*}} @_Z7pointerPim(
// CHECK-NOT: safecxx.panic
// CHECK: ret i32
int pointer(int* p, size_t i) { return p[i]; }

// CHECK-LABEL: define {{.*}} @_Z3divii(
// CHECK: %[[NZ:.*]] = icmp ne i32 %{{.*}}, 0
// CHECK: br i1 %[[NZ]], label %safecxx.cont, label %safecxx.panic
// CHECK: icmp ne i32 %{{.*}}, -2147483648
// CHECK: icmp ne i32 %{{.*}}, -1
// CHECK: sdiv i32
int div(int a, int b) safe { return a / b; }

// CHECK-LABEL: define {{.*}} @_Z3remll(
// CHECK: icmp ne i64 %{{.*}}, 0
// CHECK: icmp ne i64 %{{.*}}, -9223372036854775808
// CHECK: srem i64
long rem(long a, long b) { return a % b; }

// Unsigned division cannot overflow.
// CHECK-LABEL: define {{.*}} @_Z4udivjj(
// CHECK: icmp ne i32 %{{.*}}, 0
// CHECK-NOT: -2147483648
// CHECK: udiv i32
unsigned udiv(unsigned a, unsigned b) { return a / b; }

// CHECK-LABEL: define {{.*}} @_Z10div_assignii(
// CHECK: icmp ne i32 %{{.*}}, 0
// CHECK: sdiv i32
int div_assign(int a, int b) {
  a /= b;
  return a;
}

// A constant divisor other than 0 and -1 needs no check.
// CHECK-LABEL: define {{.*}} @_Z4cdivi(
// CHECK-NOT: safecxx.panic
// CHECK: sdiv i32
int cdiv(int a) { return a / 3; }

// Floating-point division is not checked.
// CHECK-LABEL: define {{.*}} @_Z4fdivdd(
// CHECK-NOT: safecxx.panic
// CHECK: fdiv double
double fdiv(double a, double b) { return a / b; }

// CHECK: attributes #[[PANIC]] = { cold noinline noreturn nounwind }
