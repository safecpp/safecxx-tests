// What a safe function computes with vectors and with _Complex integers is
// defined as it is for scalars: a division by zero in any element panics,
// arithmetic wraps, and conversions from floating point saturate.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.exe
// RUN: %t.exe
// RUN: not --crash %t.exe div 2>&1 | FileCheck %s --check-prefix=DIV
// RUN: not --crash %t.exe rem 2>&1 | FileCheck %s --check-prefix=DIV
// RUN: not --crash %t.exe min 2>&1 | FileCheck %s --check-prefix=MIN
// RUN: not --crash %t.exe complex 2>&1 | FileCheck %s --check-prefix=COMPLEX
// RUN: not --crash %t.exe complex-assign 2>&1 | FileCheck %s --check-prefix=COMPLEX
// RUN: %safecxx -std=c++20 -fno-exceptions -S -emit-llvm -o - %s | FileCheck %s --check-prefix=IR

// DIV: cannot divide integer type v4 {{.*}}by 0
// MIN: cannot divide v4 {{.*}}-2147483648 by -1
// COMPLEX: cannot divide integer type _Complex int by 0

#feature on safety

extern "C" void abort();
extern "C" int strcmp(const char*, const char*);

typedef int v4 __attribute__((vector_size(16)));
typedef float f4 __attribute__((vector_size(16)));
#define NOINLINE [[gnu::noinline]]
constexpr int Max = 2147483647;
constexpr int Min = -Max - 1;

NOINLINE v4 div(v4 a, v4 b) safe { return a / b; }
NOINLINE v4 rem(v4 a, v4 b) safe { return a % b; }
NOINLINE v4 add(v4 a, v4 b) safe { return a + b; }
NOINLINE v4 shl(v4 a, v4 b) safe { return a << b; }
NOINLINE v4 convert(f4 a) safe { return __builtin_convertvector(a, v4); }
NOINLINE _Complex int cdiv(_Complex int a, _Complex int b) safe { return a / b; }
NOINLINE _Complex int cassign(_Complex int a, _Complex int b) safe { a /= b; return a; }
NOINLINE _Complex int cconvert(_Complex double a) safe { return (_Complex int)a; }

// The element the mask leaves undefined still has one value.
// IR-LABEL: define {{.*}} @shuffle(
// IR: %[[V:.*]] = shufflevector
// IR-NEXT: freeze <4 x i32> %[[V]]
extern "C" v4 shuffle(v4 a) safe {
  return __builtin_shufflevector(a, a, 0, -1, 2, 3);
}

static void check(bool ok) { if (!ok) abort(); }
static bool same(v4 a, v4 b) {
  return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

int main(int argc, char** argv) {
  const char* mode = argc > 1 ? argv[1] : "";
  auto is = [mode](const char* name) { return strcmp(mode, name) == 0; };
  int zero = argc - 2;
  v4 a {8, -9, 10, Min};
  if (is("div")) return div(a, v4{1, 2, zero, 4})[0];
  if (is("rem")) return rem(a, v4{1, 2, 3, zero})[0];
  if (is("min")) return div(a, v4{1, 2, 3, zero - 1})[0];
  _Complex int c = {6, 8}, none = {zero, zero};
  if (is("complex")) return __real__ cdiv(c, none);
  if (is("complex-assign")) return __real__ cassign(c, none);

  check(same(div(a, v4{2, 2, -1, 2}), v4{4, -4, -10, Min / 2}));
  check(same(rem(a, v4{3, 2, 7, 3}), v4{2, -1, 3, -2}));
  check(same(add(a, v4{1, 1, 1, -1}), v4{9, -8, 11, Max}));
  check(same(shl(v4{1, 1, 1, 1}, v4{0, 31, 32, 33}), v4{1, Min, 1, 2}));
  float inf = __builtin_inff();
  check(same(convert(f4{1.5f, inf, -1e20f, inf - inf}), v4{1, Max, Min, 0}));
  _Complex int two = {2, 0};
  _Complex int q = cdiv(c, two);
  check(__real__ q == 3 && __imag__ q == 4);
  _Complex double large = {1e300, -2.5};
  _Complex int s = cconvert(large);
  check(__real__ s == Max && __imag__ s == -2);
}
