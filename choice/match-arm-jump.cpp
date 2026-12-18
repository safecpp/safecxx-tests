// An arm of a match may be 'return', 'break' or 'continue' in place of an
// expression. Such an arm has no value and takes no part in the type of the
// match. The borrow and initialization checks follow the jump. The errors
// in the statement itself are in match-arm-jump-errors.cpp.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

using result = std2::expected<int, std2::string>;
result get(int i) safe;

// The usual use: hand an error to the caller, keep the value.
result twice(int i) safe {
  int v = match (get(i)) -> int {
    .ok(x) => x;
    .err(e) => return .err(rel e);
  };
  return .ok(v * 2);
}

// Without a result type, the other arms give the type.
int deduced(std2::optional<int> o) safe {
  int v = match (o) {
    .some(x) => x;
    .none => return -1;
  };
  return v;
}

// Every arm may leave.
int all_leave(std2::optional<int> o) safe {
  match (o) {
    .some(x) => return x;
    .none => return 0;
  };
}

int in_loop(const std2::vector<std2::optional<int>>^ items) safe {
  int sum = 0;
  for (const std2::optional<int>^ item : items.iter()) {
    int v = match (*item) -> int {
      .some(x) if x < 0 => break;
      .some(x) => x;
      .none => continue;
    };
    sum += v;
  }
  return sum;
}

template<class T>
std2::expected<T, std2::string> pass(std2::expected<T, std2::string> r) safe {
  T v = match (rel r) -> T {
    .ok(x) => rel x;
    .err(e) => return .err(rel e);
  };
  return .ok(rel v);
}
auto use_pass(std2::expected<std2::string, std2::string> r) safe {
  return pass(rel r);
}

// An arm that leaves gives no value, so the variable is not initialized on
// its path, which does not reach the use.
int initialized(std2::optional<int> o) safe {
  int v;
  match (o) {
    .some(x) => void(v = x);
    .none => return 0;
  };
  return v;
}

// What is returned from an arm is borrow checked.
auto dangling/(a)(const int^/a fallback, std2::optional<int> o) safe -> const int^/a {
  int local = 1;
  const int^ r = match (o) -> const int^ {
    .some(x) => fallback;
    .none => return ^const local; // expected-note {{shared borrow of 'local' created here}}
    // expected-error@-1 {{'local' goes out of scope while it is still borrowed}}
    // expected-warning@-2 {{address of stack memory associated with local variable 'local' returned}}
  };
  return r;
}

// An object relocated in the arm that returns is still whole on the others.
std2::string moved(std2::optional<int> o, std2::string s) safe {
  int v = match (o) -> int {
    .some(x) => x;
    .none => return rel s;
  };
  mut s.push_back('x');
  return rel s;
}
