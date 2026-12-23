// Arithmetic that ordinary C++ leaves undefined has one result in a file with
// the safety feature: signed overflow wraps around, a shift count is taken
// modulo the width, and a floating-point value that an integer type can't
// hold gives the nearest value, a NaN zero. The optimizer can then not
// conclude that an index is in range and remove its bounds check.
// With -fsafecxx-overflow-panic overflow and an out-of-range shift panic.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -O0 %s -o %t.o0.exe
// RUN: %t.o0.exe
// RUN: not --crash %t.o0.exe index 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.o2.exe
// RUN: %t.o2.exe
// RUN: not --crash %t.o2.exe index 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: not --crash %t.o2.exe shift-index 2>&1 | FileCheck %s --check-prefix=INDEX
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -fsafecxx-overflow-panic %s -o %t.panic.exe
// RUN: %t.panic.exe in-range
// RUN: not --crash %t.panic.exe add 2>&1 | FileCheck %s --check-prefix=ADD
// RUN: not --crash %t.panic.exe sub 2>&1 | FileCheck %s --check-prefix=SUB
// RUN: not --crash %t.panic.exe mul 2>&1 | FileCheck %s --check-prefix=MUL
// RUN: not --crash %t.panic.exe neg 2>&1 | FileCheck %s --check-prefix=NEG
// RUN: not --crash %t.panic.exe inc 2>&1 | FileCheck %s --check-prefix=ADD
// RUN: not --crash %t.panic.exe dec 2>&1 | FileCheck %s --check-prefix=SUB
// RUN: not --crash %t.panic.exe compound 2>&1 | FileCheck %s --check-prefix=ADD
// RUN: not --crash %t.panic.exe shl 2>&1 | FileCheck %s --check-prefix=SHIFT
// RUN: not --crash %t.panic.exe shr 2>&1 | FileCheck %s --check-prefix=SHIFT

// INDEX: subscript is out-of-range
// ADD: adding type int overflowed
// SUB: subtracting type int overflowed
// MUL: multiplying type int overflowed
// NEG: negating type int overflowed
// SHIFT: shift count is out of range for type int

#feature on safety

extern "C" void abort();
extern "C" int strcmp(const char*, const char*);
extern "C" int printf(const char*, ...);

#define CHECK(x)                                                               \
  do {                                                                         \
    if (!(x)) unsafe {                                                         \
      printf("line %d: %s\n", __LINE__, #x);                                   \
      abort();                                                                 \
    }                                                                          \
  } while (0)

#define NOINLINE [[gnu::noinline]]
constexpr int Max = 2147483647;
constexpr int Min = -Max - 1;

NOINLINE int add(int a, int b) safe { return a + b; }
NOINLINE int sub(int a, int b) safe { return a - b; }
NOINLINE int mul(int a, int b) safe { return a * b; }
NOINLINE int neg(int a) safe { return -a; }
NOINLINE int inc(int a) safe { return ++a; }
NOINLINE int dec(int a) safe { a--; return a; }
NOINLINE int compound(int a, int b) safe { a += b; return a; }
NOINLINE int shl(int a, int n) safe { return a << n; }
NOINLINE int shr(int a, int n) safe { return a >> n; }
NOINLINE unsigned long shl_long(unsigned long a, int n) safe { return a << n; }
NOINLINE int shl_assign(int a, long n) safe { a <<= n; return a; }

NOINLINE int to_int(double d) safe { return static_cast<int>(d); }
NOINLINE unsigned to_unsigned(float f) safe { return (unsigned)f; }
NOINLINE signed char to_char(double d) safe { signed char c = d; return c; }
NOINLINE long from_long_double(long double d) safe { return long(d); }
NOINLINE int scale(int a, double by) safe { a *= by; return a; }

// Without wrapping, LLVM takes 'x - 1' to be negative, the shifted value to be
// in [-8, -1], and the index to need no check.
NOINLINE int index(const [int; 8]^ a, int x) safe {
  if (x > 0) return 0;
  return a[((x - 1) >> 28) + 8];
}
// The same through a shift count, which would have to be below 32.
NOINLINE int shift_index(const [int; 32]^ a, unsigned n) safe {
  int one = 1 << n;
  return a[n] + one;
}

template<class T>
NOINLINE T add_generic(T a, T b) safe { return a + b; }

// Panicking on overflow must not change results that fit.
void in_range() safe {
  CHECK(add(Max, Min) == -1);
  CHECK(sub(Min, -1) == -Max);
  CHECK(mul(-46341, 46340) == -2147441940);
  CHECK(neg(Max) == -Max);
  CHECK(inc(Max - 1) == Max);
  CHECK(dec(Min + 1) == Min);
  CHECK(compound(-1, 1) == 0);
  CHECK(shl(1, 31) == Min);
  CHECK(shr(Min, 31) == -1);
  // Unsigned arithmetic wraps by definition and never panics.
  CHECK(add_generic(~0u, 1u) == 0);
}

void wraps() safe {
  CHECK(add(Max, 1) == Min);
  CHECK(sub(Min, 1) == Max);
  CHECK(mul(Max, 2) == -2);
  CHECK(mul(Min, -1) == Min);
  CHECK(neg(Min) == Min);
  CHECK(inc(Max) == Min);
  CHECK(dec(Min) == Max);
  CHECK(compound(Max, Max) == -2);
  CHECK(add_generic(9223372036854775807L, 1L) < 0);
  CHECK(shl(3, 32) == 3);
  CHECK(shl(3, 33) == 6);
  CHECK(shl(1, -1) == Min);
  CHECK(shr(-8, 34) == -2);
  CHECK(shl_long(1, 64) == 1);
  CHECK(shl_long(1, -1) == 1ul << 63);
  CHECK(shl_assign(1, 4294967297L) == 2);
}

void saturates() safe {
  double inf = __builtin_inf();
  double nan = inf - inf;
  CHECK(to_int(1e300) == Max);
  CHECK(to_int(-1e300) == Min);
  CHECK(to_int(inf) == Max);
  CHECK(to_int(nan) == 0);
  CHECK(to_int(-3.9) == -3);
  CHECK(to_unsigned(-1.0f) == 0);
  CHECK(to_unsigned(1e20f) == ~0u);
  CHECK(to_char(300.0) == 127);
  CHECK(to_char(-300.0) == -128);
  CHECK(from_long_double(1e40L) == 9223372036854775807L);
  CHECK(from_long_double(-5.5L) == -5);
  CHECK(scale(Max, 4.0) == Max);
  CHECK(scale(10, 1.5) == 15);
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return strcmp(mode, name) == 0; };
  int low = Min + 1 - argc / 2;
  [int; 8] small { };
  [int; 32] table { };
  if (is("index")) return index(^const small, low);
  if (is("shift-index")) return shift_index(^const table, 40u * argc);
  if (is("add")) return add(Max, argc);
  if (is("sub")) return sub(Min, argc);
  if (is("mul")) return mul(Max, argc);
  if (is("neg")) return neg(low);
  if (is("inc")) return inc(Max);
  if (is("dec")) return dec(Min);
  if (is("compound")) return compound(Max, argc);
  if (is("shl")) return shl(argc, 32);
  if (is("shr")) return shr(argc, -1);

  in_range();
  if (is("in-range")) return 0;
  wraps();
  saturates();
  return 0;
}
