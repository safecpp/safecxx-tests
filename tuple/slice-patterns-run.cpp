// The values that slice patterns bind and the arms they choose, for slices,
// arrays, tuples and classes, with elements counted from both ends, bound rest
// patterns, patterns inside patterns, or-patterns, and relocation.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t
// RUN: env ASAN_OPTIONS=detect_leaks=1 %t

#feature on safety
#include <std2.h>

using std2::vector;
using std2::string;

void check(bool ok, std2::string_view what) safe {
  if (!ok) std2::panic(what);
}
#define CHECK(...) check((__VA_ARGS__), #__VA_ARGS__)

// match s { [] => 0, [x] => *x, [first, rest @ ..] => first + sum(rest) }
int sum(const [int; dyn]^ s) safe {
  return match(*s) {
    [] => 0;
    [x] => x;
    [first, ^rest @ ..] => first + sum(rest);
  };
}

bool palindrome(const [int; dyn]^ s) safe {
  return match(*s) {
    [first, ^middle @ .., last] => first == last && palindrome(middle);
    [_] | [] => true;
  };
}

int shape(const [int; dyn]^ s) safe {
  return match(*s) {
    [1, .., 9] => 1;
    [1, 2, ..] => 2;
    [.., 8, 9] => 3;
    [0..10, _, _] => 4;
    [x, .., y] if (x == y) => 5;
    [_, _, _, ..] => 6;
    _ => 7;
  };
}

void slices() safe {
  vector<int> v{1, 2, 3, 4, 5};
  CHECK(sum(v.slice()) == 15);
  CHECK(sum(std2::subslice(v.slice(), 0, 0)) == 0);
  CHECK(!palindrome(v.slice()));
  [int; 5] p{1, 2, 3, 2, 1};
  [int; 4] q{1, 2, 2, 1};
  CHECK(palindrome(^const p));
  CHECK(palindrome(^const q));
  [int; 2] a{1, 9};
  [int; 3] b{1, 2, 7}, c{5, 8, 9}, d{3, 0, 0}, e{30, 1, 30}, f{30, 1, 31};
  [int; 1] g{1};
  CHECK(shape(^const a) == 1);
  CHECK(shape(^const b) == 2);
  CHECK(shape(^const c) == 3);
  CHECK(shape(^const d) == 4);
  CHECK(shape(^const e) == 5);
  CHECK(shape(^const f) == 6);
  CHECK(shape(^const g) == 7);
}

// Writing through several parts of one slice at once.
void rotate([int; dyn]^ s) safe {
  match(mut *s) {
    [^first, ^middle @ .., ^last] => {
      std2::swap(first, last);
      mut (*middle)[0] = 7;
      for (int^ x : middle) *x += 100;
    }
    _ => {}
  };
}

void writes() safe {
  vector<int> v{1, 2, 3, 4};
  rotate(mut v.slice());
  CHECK(v[0] == 4 && v[1] == 107 && v[2] == 103 && v[3] == 1);
  [string; 3] names{string("a"), string("b"), string("c")};
  match(mut names) {
    [^first, ^others @ ..] => {
      mut first->append("1");
      for (string^ s : others) mut s->append("2");
      CHECK((*others)~length == 2);
    }
  };
  CHECK(names[0] == string("a1") && names[1] == string("b2") && names[2] == string("c2"));
}

struct point { int x, y, z; };
choice token {
  words(vector<int>),
  pair((int, int, int)),
};

int nested(const token^ t) safe {
  return match(*t) {
    .words(^const w) => match(*w->slice()) {
      [] => 0;
      [.., last] => last;
    };
    .pair([a, ..]) => a;
  };
}

void aggregates() safe {
  (int, char, long, bool) t{1, 'b', 3l, true};
  CHECK(match(t) { [a, .., d] => d && a == 1; });
  CHECK(match(t) { [.., c, _] => c == 3; });
  CHECK(match(t) { [..] => true; });
  CHECK(match(point{1, 2, 3}) { [.., z] => z; } == 3);
  CHECK(nested(^const token::words(vector<int>{1, 2, 3})) == 3);
  CHECK(nested(^const token::words(vector<int>{})) == 0);
  CHECK(nested(^const token::pair((4, 5, 6))) == 4);

  // The rest of an array is a slice, whose length is known.
  int c[4] = {1, 2, 3, 4};
  CHECK(match(c) { [_, r @ .., _] => r~length == 2 && r[0] == 2 && r[1] == 3; });
  CHECK(match(c) { [_, _, _, _, r @ ..] => r~length; } == 0);
  using row = [int; 2];
  [row; 3] m{row{1, 2}, row{3, 4}, row{5, 6}};
  CHECK(match(m) { [[a, ..], .., [.., b]] => a * 10 + b; } == 16);

  // The branch that matches says which element is bound.
  auto either = [](const [int; dyn]^ s) safe -> int {
    return match(*s) {
      [0, x, ..] | [.., x, 0] => x;
      _ => -1;
    };
  };
  [int; 3] l{0, 5, 6}, r{4, 7, 0}, n{1, 2, 3};
  CHECK(either(^const l) == 5 && either(^const r) == 7 && either(^const n) == -1);
}

// Elements of an array can be relocated out, and the others are destroyed.
void relocation() safe {
  [string; 3] a{string("a long enough string to allocate"), string("two"), string("three")};
  string last = match(rel a) {
    [.., rel z] => rel z;
  };
  CHECK(last == string("three"));
}

template<class T> int ends(const T^ t) safe {
  return match(*t) { [a, .., b] => a + b; _ => 0; };
}

int main() safe {
  slices();
  writes();
  aggregates();
  relocation();
  [int; 3] a{1, 2, 3};
  CHECK(ends(^const a) == 4);
  CHECK(ends<[int; dyn]>(^const a) == 4);
}
