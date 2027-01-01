// match in constant expressions: choice alternatives with payloads, optional
// and expected, integer and range patterns, guards, binding modes, block
// arms, and arms that leave the match with 'return', 'break', 'continue' or
// 'return?', which end the statement the match is in.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -O1 -DRUN %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>

choice shape { default empty, circle(int), rect(int, int) };
constexpr int area(const shape^ s) safe {
  return match(*s) -> int { .empty => 0; .circle(r) => 3 * r * r; .rect([w, h]) => w * h; };
}
constexpr int a1() safe { shape s = .circle(2); return area(s); }
constexpr int a2() safe { shape s = .rect(3, 4); return area(s); }
constexpr int a3() safe { shape s{}; return area(s); }
static_assert(a1() == 12);
static_assert(a2() == 12);
static_assert(a3() == 0);
constexpr int opt(std2::optional<int> o) safe { return match(o) -> int { .some(x) => x; .none => -1; }; }
static_assert(opt(.some(3)) == 3);
static_assert(opt(.none) == -1);
constexpr int guard(int n) safe { return match(n) -> int { 0 => 10; 1..=4 => 20; x if x > 100 => 30; _ => 40; }; }
static_assert(guard(0) == 10 && guard(3) == 20 && guard(500) == 30 && guard(50) == 40);
constexpr std2::expected<int, int> half(int n) safe { if (n % 2) return .err(n); return .ok(n / 2); }
constexpr std2::expected<int, int> quarter(int n) safe {
  int h = return? half(n);
  int q = return? half(h);
  return .ok(q);
}
constexpr int show(std2::expected<int, int> r) safe { return match(r) -> int { .ok(v) => v; .err(e) => -e; }; }
static_assert(show(quarter(8)) == 2);
static_assert(show(quarter(6)) == -3);
static_assert(show(quarter(7)) == -7);
constexpr int loop() safe {
  int total = 0;
  for (int i = 0; i < 10; ++i) {
    int v = match(i) -> int { 2 => continue; 6 => break; _ => i; };
    total += v;
  }
  return total;
}
static_assert(loop() == 0 + 1 + 3 + 4 + 5);
constexpr int block(int n) safe {
  return match(n) -> int { 0 => { int a = 5; a * 2; } _ => { if (n > 9) return -1; n + 1; } };
}
static_assert(block(0) == 10 && block(3) == 4 && block(20) == -1);

// Binding modes: a borrow of the payload, a copy and a relocation.
constexpr int modes() safe {
  std2::optional<int> a = .some(5);
  int by_borrow = match(a) -> int { .some(^const x) => *x; .none => 0; };
  int by_copy = match(a) -> int { .some(cpy x) => x; .none => 0; };
  int by_rel = match(rel a) -> int { .some(rel x) => x; .none => 0; };
  return by_borrow + by_copy + by_rel;
}
static_assert(modes() == 15);

// A match that is a statement, and one that gives an lvalue.
constexpr int statement(int n) safe {
  int r = 0;
  match(n) -> void { 0 => { r = 1; } _ => { r = 2; } };
  return r;
}
static_assert(statement(0) == 1 && statement(9) == 2);

// The concise form, which is whether the operand matches: both answers, and
// with a guard.
constexpr bool is_circle(const shape^ s) safe { return match(*s; .circle(r)); }
constexpr bool big_circle(const shape^ s) safe { return match(*s; .circle(r) if r > 5); }
constexpr int concise() safe {
  shape c = .circle(9), small = .circle(2), r = .rect(1, 2);
  return (is_circle(c) ? 1 : 0) + (is_circle(r) ? 10 : 0) +
         (big_circle(c) ? 100 : 0) + (big_circle(small) ? 1000 : 0) +
         (big_circle(r) ? 10000 : 0);
}
static_assert(concise() == 101);

// A match outside every function, in the initializer of a constant and in a
// static_assert, whose operand and bindings have no function to belong to.
constexpr int outside = match(std2::optional<int>(.some(3))) -> int { .some(v) => v; .none => 0; };
static_assert(outside == 3);
constexpr std2::optional<int> constant_operand = .some(4);
constexpr int from_constant = match(constant_operand) -> int { .some(cpy v) => v + 1; .none => 0; };
static_assert(from_constant == 5);
static_assert(match(std2::optional<int>(.none)) -> int { .some(v) => v; .none => 7; } == 7);
static_assert(match(constant_operand; .some(v) if v > 3));

// An arm that can't be evaluated is reported where it is.
int at_run_time(int); // expected-note {{declared here}}
constexpr int not_constant(int n) {
  return match(n) -> int { 0 => 1; _ => at_run_time(n); }; // expected-note {{non-constexpr function 'at_run_time' cannot be used in a constant expression}}
}
static_assert(not_constant(0) == 1);
#ifndef RUN
constexpr int bad = not_constant(2); // expected-error {{must be initialized by a constant expression}} expected-note {{in call to 'not_constant(2)'}}
#endif

#ifdef RUN
// The same functions give the same answers when they run.
int main(int argc, char**) {
  int z = argc - 1;
  bool ok = a1() == 12 && a2() == 12 && a3() == 0 && opt(.some(3 + z)) == 3 &&
            guard(z) == 10 && guard(3 + z) == 20 && guard(500 + z) == 30 &&
            show(quarter(8 + z)) == 2 && show(quarter(6 + z)) == -3 &&
            show(quarter(7 + z)) == -7 && loop() == 13 && block(z) == 10 &&
            block(20 + z) == -1 && modes() == 15 && statement(z) == 1 &&
            concise() == 101;
  return ok ? 0 : 1;
}
#endif
