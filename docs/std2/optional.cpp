// The examples of spec/std2-guide/optional.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: some and none
void some_and_none() safe {
  optional<int> nothing;  // the same as .none
  optional<int> five = .some(5);
  int n = match (five) -> int {
    .some(x) => x;
    .none => 0;
  };
  assert(n == 5 && nothing.is_none());
}

// example: return? setup
optional<int> add(optional<int> a, optional<int> b) safe {
  int x = return? a;  // returns .none from 'add' if 'a' is .none
  int y = return? b;
  return .some(x + y);
}

// example: return?
void propagate() safe {
  assert(add(.some(1), .some(2)) == optional<int>(.some(3)));
  assert(add(.some(1), .none).is_none());
}

// example: is_some
void is_some() safe {
  optional<int> o = .some(5);
  assert(o.is_some());
}

// example: is_none
void is_none() safe {
  optional<int> o = .none;
  assert(o.is_none());
}

// example: operator==
void equal_optionals() safe {
  optional<int> a = .some(1);
  optional<int> b = .some(1);
  optional<int> c = .none;
  assert(a == b && a != c);
}

// example: or_panic
void or_panic() safe {
  optional<string> o = .some(string("text"));
  string s = (rel o).or_panic();  // 'o' can't be used after this
  assert(s == "text");
}

// example: expect
void expect() safe {
  vector<int> v = {1, 2};
  int last = (mut v.pop_back()).expect("the list is never empty");
  assert(last == 2);
}

// example: unwrap
void unwrap() safe {
  optional<int> o = .some(5);
  assert(o.unwrap() == 5);  // warning: use or_panic()
}

// example: unwrap_or
void unwrap_or() safe {
  optional<int> width = .none;
  assert(width.unwrap_or(80) == 80);
}

// example: unwrap_or_else
void unwrap_or_else() safe {
  optional<string> name = .none;
  string s = (rel name).unwrap_or_else([]() safe { return string("unnamed"); });
  assert(s == "unnamed");
}

// example: ok_or
void ok_or() safe {
  optional<int> port = .none;
  expected<int, string> r = port.ok_or(string("no port given"));
  string e = (rel r).err_or_panic();
  assert(e == "no port given");
}

// example: ok_or_else
void ok_or_else() safe {
  optional<int> port = .some(80);
  auto r = port.ok_or_else([]() safe { return string("no port given"); });
  int n = (rel r).or_panic();
  assert(n == 80);
}

// example: map
void map_value() safe {
  optional<int> o = .some(4);
  optional<double> half = o.map([](int x) safe { return x / 8.0; });
  assert(half.or_panic() == 0.5);
}

// example: and_then
void and_then() safe {
  auto half = [](int x) safe -> optional<int> {
    if (x % 2 != 0) return .none;
    return .some(x / 2);
  };
  optional<int> six = .some(6);
  assert(six.and_then(half) == optional<int>(.some(3)));
  assert(six.and_then(half).and_then(half).is_none());  // 3 is odd
}

// example: filter
void filter() safe {
  auto positive = [](int x) safe { return x > 0; };
  optional<int> a = .some(3);
  optional<int> b = .some(-3);
  assert(a.filter(positive).is_some());
  assert(b.filter(positive).is_none());
}

// example: and_
void and_() safe {
  optional<int> user = .some(7);
  optional<string> name = .some(string("Ada"));
  string s = user.and_(rel name).or_panic();
  assert(s == "Ada");
}

// example: or_
void or_() safe {
  optional<int> from_user = .none;
  optional<int> from_file = .some(2);
  assert(from_user.or_(from_file).or_panic() == 2);
}

// example: or_else
void or_else() safe {
  optional<int> cached = .none;
  auto compute = []() safe -> optional<int> { return .some(42); };
  assert(cached.or_else(compute).or_panic() == 42);
}

// example: zip
void zip() safe {
  optional<int> width = .some(3);
  optional<int> height = .some(4);
  pair<int, int> size = width.zip(height).or_panic();
  assert(size.first == 3 && size.second == 4);
}

// example: as_ref
void as_ref() safe {
  optional<string> o = .some(string("text"));
  auto size = o.as_ref().map([](const string^ s) safe { return s->size(); });
  assert(size.or_panic() == 4);
  assert(o.is_some());  // the string is still there
}

// example: as_mut
void as_mut() safe {
  optional<string> o = .some(string("text"));
  mut (mut o.as_mut()).or_panic()->append("!");
  string s = (rel o).or_panic();
  assert(s == "text!");
}

// example: take
void take() safe {
  optional<string> o = .some(string("text"));
  optional<string> taken = mut o.take();
  assert(o.is_none());
  string s = (rel taken).or_panic();
  assert(s == "text");
}

// example: take_if
void take_if() safe {
  optional<int> o = .some(5);
  assert((mut o.take_if([](int^ x) safe { return *x > 9; })).is_none());
  assert(o.is_some());
  assert((mut o.take_if([](int^ x) safe { return *x == 5; })).is_some());
  assert(o.is_none());
}

// example: replace
void replace_value() safe {
  optional<int> o = .some(1);
  optional<int> old = mut o.replace(2);
  assert(old == optional<int>(.some(1)));
  assert(o == optional<int>(.some(2)));
}

// example: insert
void insert() safe {
  optional<int> o = .none;
  int^ x = mut o.insert(1);
  *x += 1;
  assert(o == optional<int>(.some(2)));
}

// example: get_or_insert
void get_or_insert() safe {
  optional<int> count = .none;
  *mut count.get_or_insert(0) += 1;  // stores 0 first
  *mut count.get_or_insert(0) += 1;  // finds 1
  assert(count == optional<int>(.some(2)));
}

// example: FnMut setup
template<class F>
requires FnMut<F, bool, int>
int count_if_accepted(int x, F accept) safe {
  return mut accept(^x) ? 1 : 0;
}

// example: FnMut
void fn_mut() safe {
  assert(count_if_accepted(4, [](int^ x) safe { return *x > 3; }) == 1);
}
// end

int main() {
  some_and_none(); propagate(); is_some(); is_none(); equal_optionals();
  or_panic(); expect(); unwrap(); unwrap_or(); unwrap_or_else(); ok_or();
  ok_or_else(); map_value(); and_then(); filter(); and_(); or_(); or_else();
  zip(); as_ref(); as_mut(); take(); take_if(); replace_value(); insert();
  get_or_insert(); fn_mut();
}
