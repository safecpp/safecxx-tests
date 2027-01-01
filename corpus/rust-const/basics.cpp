// Control flow in constants: a conditional initializer, a match with a
// guard on a tuple, recursion, a while loop over a tuple, and an endless loop
// left by return.
//
// Translated from rust-lang/rust tests/ui/consts/control-flow/basics.rs
// (MIT/Apache-2.0, see THIRD_PARTY.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
// expected-no-diagnostics
constexpr unsigned X = 4;
constexpr unsigned Y = 5;
constexpr unsigned ABS_DIFF = X < Y ? Y - X : X - Y;

constexpr unsigned abs_diff(unsigned a, unsigned b) safe {
  return match((a, b)) -> unsigned {
    [big, little] if big > little => big - little;
    [little, big] => big - little;
  };
}
constexpr unsigned gcd(unsigned a, unsigned b) safe {
  if (b == 0) return a;
  return gcd(b, a % b);
}
constexpr unsigned long long fib(unsigned long long n) safe {
  if (n == 0) return 0;
  (unsigned long long, unsigned long long) f = (0ull, 1ull);
  unsigned long long i = 1;
  while (i < n) {
    f = (f.1, f.0 + f.1);
    i += 1;
  }
  return f.1;
}
constexpr bool is_prime(unsigned long long n) safe {
  if (n % 2 == 0) return false;
  unsigned long long div = 3;
  while (true) {
    if (n % div == 0) return false;
    if (div * div > n) return true;
    div += 2;
  }
}
static_assert(abs_diff(4, 5) == abs_diff(5, 4));
static_assert(ABS_DIFF == abs_diff(5, 4));
static_assert(gcd(48, 18) == 6);
static_assert(gcd(18, 48) == 6);
static_assert(fib(2) == 1);
static_assert(fib(8) == 21);
static_assert(is_prime(113));
static_assert(!is_prime(117));
