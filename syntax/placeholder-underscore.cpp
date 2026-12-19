// C++26 placeholder variables and the wildcard pattern both spell '_' and do
// not clash: in a pattern '_' is always the wildcard and binds nothing, and
// in an expression '_' names the one placeholder variable in scope.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++26 -fsyntax-only -Xclang -verify %s
// expected-no-diagnostics

#feature on safety

choice E { a(int), b(int), c };

int wildcard(E e) safe {
  auto _ = 1;
  auto _ = 2;
  return match (e) {
    .a(x) => x;
    .b(_) => 0;
    _ => -1;
  };
}

// The wildcard binds nothing, so '_' in an arm is the variable declared
// before the match, not the payload.
constexpr int outer = 7;
int one_named(E e) safe {
  int _ = outer;
  return match (e) {
    .a(_) => _;
    _ => _;
  };
}

int binding((int, int) t) safe {
  auto [_, y] = t;
  return match (t) {
    [_, z] => z + y;
  };
}
