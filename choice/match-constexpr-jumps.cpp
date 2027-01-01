// An arm of a match that leaves it, with 'return', 'break', 'continue' or
// 'return?', wherever the match is in an expression: nested in another
// match, in a function argument, a condition, an operand, an initializer,
// an expression statement, a lambda. The statement that holds the expression
// ends the way the arm left, and the objects of the scopes that are left,
// the temporaries of the expression among them, are destroyed once.
//
// Each case is checked in a constant expression and again when the program
// runs, from the one list below: the constant evaluator carries such a jump
// out of an expression in a way of its own, and must agree with the
// compiled code.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -O0 %s -lstdc++ -o %t && %t
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt && %t.opt
// expected-no-diagnostics

#feature on safety
#include <std2.h>
#include <cstdio>

using O = std2::optional<int>;
constexpr O some(int v) safe { return .some(v); }
constexpr O none() safe { return .none; }
constexpr int twice(int x) safe { return x * 2; }
constexpr int add3(int a, int b, int c) safe { return a + b + c; }

// 1 nested matches: the inner arm returns from the function.
constexpr int nested(O a, O b) safe {
  int x = match(a) -> int {
    .some(v) => match(b) -> int { .some(w) => v + w; .none => return -2; };
    .none => return -1;
  };
  return x * 10;
}

// 2 in a function argument, and in one of several.
constexpr O in_argument(O a) safe { return .some(twice(return? a)); }
constexpr O in_arguments(O a, O b, O c) safe { return .some(add3(return? a, return? b, return? c)); }

// 3 in conditions.
constexpr O in_if(O a) safe { if ((return? a) > 2) return .some(1); return .some(0); }
constexpr O in_while(O a) safe { int n = 0; while (n < (return? cpy a)) ++n; return .some(n); }
constexpr O in_for(O a) safe { int t = 0; for (int i = 0; i < (return? cpy a); ++i) t += i; return .some(t); }
constexpr O in_switch(O a) safe { int v = return? a; switch (v) { case 1: return .some(10); default: return .some(20); } }

// 4 in operators.
constexpr O in_and(bool first, O a) safe { bool r = first && (return? a) > 0; return .some(r ? 1 : 0); }
constexpr O in_ternary(bool c, O a) safe { int r = c ? (return? a) : 7; return .some(r); }
constexpr O in_compound(O a) safe { int t = 1; t += return? a; return .some(t); }
constexpr O in_return(O a, O b) safe { return .some((return? a) + (return? b)); }

// 5 loops: break and continue from inside nested expressions; return? in a loop.
constexpr int loops() safe {
  int t = 0;
  for (int i = 0; i < 10; ++i) {
    t += twice(match(i) -> int { 3 => continue; 6 => break; _ => i; });
  }
  return t;
}
constexpr O sum_until(int n) safe {
  int t = 0;
  for (int i = 0; i < n; ++i) t += return? (i == 5 ? none() : some(i));
  return .some(t);
}
constexpr int inner_loop() safe {
  int t = 0;
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 5; ++j) {
      int v = match(j) -> int { 2 => break; _ => j; };
      t += v;
    }
    ++t;
  }
  return t;
}

// 6 a lambda: return? leaves the lambda, not the function around it.
constexpr int in_lambda(O a) safe {
  auto f = [](O x) safe -> O { int v = return? x; return .some(v + 1); };
  return f(a).unwrap_or(-1) * 10;
}

// 7 a member initializer and an aggregate.
struct P { int a; int b; };
constexpr O in_aggregate(O x) safe { P p{1, return? x}; return .some(p.a + p.b); }

// 8 objects with destructors in scope when the jump happens.
struct Counts/(a) { int^/a count; constexpr Counts(int^/a c) safe : count(c) { } constexpr ~Counts() safe { *count += 1; } };
constexpr int destroyed(O a) safe {
  int n = 0;
  {
    Counts outer(^n);
    O r = [](O x) safe -> O { int v = return? x; return .some(v); }(a);
  }
  return n;
}

// 9 a jump out of the scope of an object with a destructor: the destructor runs once.
constexpr int leaves_scope(O a) safe {
  int n = 0;
  O r = [](int^ counter, O x) safe -> O {
    Counts local(counter);
    int v = return? x;
    return .some(v);
  }(^n, a);
  return n * 10 + (r.is_some() ? 1 : 0);
}

// 10 in a loop: each iteration's object is destroyed whether the arm continues, breaks or goes on.
constexpr int loop_scopes() safe {
  int n = 0;
  for (int i = 0; i < 6; ++i) {
    Counts each(^n);
    int v = match(i) -> int { 1 => continue; 4 => break; _ => i; };
    (void)v;
  }
  return n;
}

// 11 a temporary in the expression that holds the match.
constexpr int second(Counts c, int v) safe { return v; }
constexpr int with_temporary(O a) safe {
  int n = 0;
  O r = [](int^ counter, O x) safe -> O {
    int v = second(Counts(counter), return? x);
    return .some(v);
  }(^n, a);
  return n;
}

#define CASES(CASE) \
  CASE(nested(some(1), some(2)) == 30) \
  CASE(nested(some(1), none()) == -2) \
  CASE(nested(none(), some(1)) == -1) \
  CASE(in_argument(some(4)).unwrap_or(0) == 8) \
  CASE(in_argument(none()).is_none()) \
  CASE(in_arguments(some(1), some(2), some(3)).unwrap_or(0) == 6) \
  CASE(in_arguments(some(1), none(), some(3)).is_none()) \
  CASE(in_if(some(3)).unwrap_or(9) == 1) \
  CASE(in_if(some(1)).unwrap_or(9) == 0) \
  CASE(in_if(none()).is_none()) \
  CASE(in_while(some(3)).unwrap_or(9) == 3) \
  CASE(in_while(none()).is_none()) \
  CASE(in_for(some(4)).unwrap_or(9) == 6) \
  CASE(in_for(none()).is_none()) \
  CASE(in_switch(some(1)).unwrap_or(9) == 10) \
  CASE(in_switch(none()).is_none()) \
  CASE(in_and(false, none()).unwrap_or(9) == 0) \
  CASE(in_and(true, none()).is_none()) \
  CASE(in_and(true, some(1)).unwrap_or(9) == 1) \
  CASE(in_ternary(false, none()).unwrap_or(9) == 7) \
  CASE(in_ternary(true, none()).is_none()) \
  CASE(in_compound(some(2)).unwrap_or(9) == 3) \
  CASE(in_compound(none()).is_none()) \
  CASE(in_return(some(2), some(3)).unwrap_or(9) == 5) \
  CASE(in_return(some(2), none()).is_none()) \
  CASE(loops() == 2 * (0 + 1 + 2 + 4 + 5)) \
  CASE(sum_until(5).unwrap_or(0) == 10) \
  CASE(sum_until(6).is_none()) \
  CASE(inner_loop() == 3 * (0 + 1) + 3) \
  CASE(in_lambda(some(1)) == 20) \
  CASE(in_lambda(none()) == -10) \
  CASE(in_aggregate(some(2)).unwrap_or(0) == 3) \
  CASE(in_aggregate(none()).is_none()) \
  CASE(destroyed(some(1)) == 1) \
  CASE(destroyed(none()) == 1) \
  CASE(leaves_scope(some(1)) == 11) \
  CASE(leaves_scope(none()) == 10) \
  CASE(loop_scopes() == 5) \
  CASE(with_temporary(some(1)) == 1) \
  CASE(with_temporary(none()) == 1) \

#define IN_A_CONSTANT_EXPRESSION(...) static_assert(__VA_ARGS__);
CASES(IN_A_CONSTANT_EXPRESSION)

// Not inlined, so that the compiler can't work the case out beforehand.
[[gnu::noinline]] static int check(bool holds, const char* text) {
  if (!holds) std::printf("when run: %s\n", text);
  return holds ? 0 : 1;
}

int main() {
  int failed = 0;
#define WHEN_RUN(...) failed += check(__VA_ARGS__, #__VA_ARGS__);
  CASES(WHEN_RUN)
  return failed;
}
