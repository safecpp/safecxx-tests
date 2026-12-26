// The examples of spec/std2-guide/expected.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: ok and err setup
expected<int, string> divide(int a, int b) safe {
  if (b == 0) return .err(string("division by zero"));
  return .ok(a / b);
}

// example: ok and err
void ok_and_err() safe {
  string text = match (divide(1, 0)) -> string {
    .ok(n) => to_string(n);
    .err(message) => rel message;
  };
  assert(text == "division by zero");
}

// example: return? setup
expected<int, string> average(int sum, int count) safe {
  int whole = return? divide(sum, count);  // returns the error from 'average'
  return .ok(whole);
}

// example: return?
void propagate() safe {
  assert(average(10, 5).or_panic() == 2);
  assert(average(10, 0).err_or_panic() == "division by zero");
}

// example: is_ok
void is_ok() safe {
  expected<int, string> r = .ok(5);
  assert(r.is_ok());
}

// example: is_err
void is_err() safe {
  expected<int, string> r = .err(string("not found"));
  assert(r.is_err());
}

// example: operator==
void equal_expecteds() safe {
  expected<int, int> a = .ok(1);
  expected<int, int> b = .ok(1);
  expected<int, int> c = .err(1);
  assert(a == b && a != c);
}

// example: or_panic
void or_panic() safe {
  expected<int, string> r = .ok(5);
  int n = (rel r).or_panic();  // 'r' can't be used after this
  assert(n == 5);
}

// example: expect
void expect() safe {
  expected<int, parse_error> r = parse<int>("42");
  int n = (rel r).expect("the text is a number");
  assert(n == 42);
}

// example: err_or_panic
void err_or_panic() safe {
  expected<int, string> r = .err(string("not found"));
  string e = (rel r).err_or_panic();
  assert(e == "not found");
}

// example: unwrap
void unwrap() safe {
  expected<int, int> r = .ok(5);
  assert(r.unwrap() == 5);  // warning: use or_panic()
}

// example: unwrap_err
void unwrap_err() safe {
  expected<int, int> r = .err(7);
  assert(r.unwrap_err() == 7);  // warning: use err_or_panic()
}

// example: unwrap_or
void unwrap_or() safe {
  assert(parse<int>("many").unwrap_or(1) == 1);
}

// example: unwrap_or_else
void unwrap_or_else() safe {
  expected<int, string> r = .err(string("four"));
  int n = (rel r).unwrap_or_else([](string e) safe { return int(e.size()); });
  assert(n == 4);
}

// example: ok_
void ok_() safe {
  optional<int> n = parse<int>("42").ok_();
  assert(n == optional<int>(.some(42)));
}

// example: err_
void err_() safe {
  expected<int, string> r = .err(string("not found"));
  optional<string> e = (rel r).err_();
  string message = (rel e).or_panic();
  assert(message == "not found");
}

// example: map
void map_value() safe {
  expected<int, string> r = .ok(4);
  double half = (rel r).map([](int x) safe { return x / 8.0; }).or_panic();
  assert(half == 0.5);
}

// example: map_err
void map_err() safe {
  expected<int, int> r = .err(404);
  string named = r.map_err([](int code) safe { return to_string(code); }).err_or_panic();
  assert(named == "404");
}

// example: and_then
void and_then() safe {
  auto half = [](int x) safe -> expected<int, string> {
    if (x % 2 != 0) return .err(string("odd"));
    return .ok(x / 2);
  };
  expected<int, string> r = .ok(6);
  string e = (rel r).and_then(half).and_then(half).err_or_panic();
  assert(e == "odd");  // half of 6 is 3
}

// example: or_else
void or_else() safe {
  auto ignore_missing = [](int code) safe -> expected<int, int> {
    if (code == 404) return .ok(0);
    return .err(code);
  };
  expected<int, int> missing = .err(404);
  expected<int, int> broken = .err(500);
  assert(missing.or_else(ignore_missing).or_panic() == 0);
  assert(broken.or_else(ignore_missing).err_or_panic() == 500);
}

// example: as_ref
void as_ref() safe {
  expected<string, int> r = .ok(string("text"));
  assert(r.as_ref().or_panic()->size() == 4);
  assert(r.is_ok());  // the string is still there
}

// example: as_mut
void as_mut() safe {
  expected<string, int> r = .ok(string("text"));
  mut (mut r.as_mut()).or_panic()->append("!");
  string s = (rel r).or_panic();
  assert(s == "text!");
}
// end

int main() {
  ok_and_err(); propagate(); is_ok(); is_err(); equal_expecteds(); or_panic();
  expect(); err_or_panic(); unwrap(); unwrap_err(); unwrap_or();
  unwrap_or_else(); ok_(); err_(); map_value(); map_err(); and_then();
  or_else(); as_ref(); as_mut();
}
