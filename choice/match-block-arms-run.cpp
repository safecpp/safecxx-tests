// Block arms and unwrap expressions, Rust's block arms and '?':
//  - '=> { ...; e; }' is a block whose value is that of its last
//    expression statement, as in a GNU statement expression; the ';' after
//    the block may be left out. One whose last statement doesn't
//    complete (return, break, continue, a [[noreturn]] call, or an if
//    neither of whose branches completes) has no value.
//  - 'return? e' is the payload of e's [[safety::unwrap]] alternative, and
//    otherwise returns e's alternative, with its payload, from the
//    function. 'break? e' and 'continue? e' leave or continue the loop.
//    The operand is relocated.
// Drops are counted, so a leak or a double drop fails the run.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -DERRORS %s

#feature on safety
#include <std2.h>

int live = 0;

struct counted {
  int v;
  explicit counted(int v) safe : v(v) { unsafe { ++live; } }
  counted(const counted^ rhs) safe : v(rhs->v) { unsafe { ++live; } }
  ~counted() safe { unsafe { --live; } }
};

int live_count() safe { unsafe { return live; } }

choice shape {
  circle(int),
  square(int),
  none
};

int area(shape s) safe {
  return match(s) {
    .circle(r) => {
      int r2 = r * r;
      3 * r2;
    };
    .square(a) => { a * a; }
    .none => { return -1; }
  };
}

// A block arm whose value has a class type.
int made(shape s) safe {
  counted c = match(s) {
    .circle(r) => { counted t(r); rel t; }
    .square(a) => { int b = a + 1; counted{b}; }
    .none => counted(0);
  };
  return c.v;
}

int classify(int n) safe {
  int count = 0;
  for (int i = 0; i < n; ++i) {
    match(i % 3) {
      0 => { continue; }
      1 => {
        if (i > 6) break;
        else { ++count; continue; }
      }
      _ => { count += 10; }
    };
  }
  return count;
}

std2::expected<int, counted> parse(int x) safe {
  if (x < 0) return .err(counted(x));
  return .ok(x * 2);
}

std2::expected<int, counted> sum2(int a, int b) safe {
  int x = return? parse(a);
  std2::expected<int, counted> rb = parse(b);
  int y = return? rb;
  return .ok(x + y);
}

std2::optional<int> first_even(const std2::vector<int>^ v) safe {
  for (int x : v) {
    if (x % 2 == 0) return .some(x);
  }
  return .none;
}

std2::optional<int> half_of_first_even(const std2::vector<int>^ v) safe {
  int x = return? first_even(v);
  return .some(x / 2);
}

int sum_until_none(std2::vector<std2::optional<counted>> v) safe {
  int total = 0;
  for (std2::optional<counted> o : (rel v).into_iter()) {
    counted c = break? rel o;
    total += c.v;
  }
  return total;
}

int sum_skipping_none(std2::vector<std2::optional<int>> v) safe {
  int total = 0;
  for (std2::optional<int> o : (rel v).into_iter())
    total += continue? rel o;
  return total;
}

int main() safe {
  if (area(.circle(2)) != 12 || area(.square(3)) != 9 || area(.none) != -1)
    return 1;
  if (made(.circle(4)) != 4 || made(.square(4)) != 5 || made(.none) != 0 ||
      live_count() != 0)
    return 10;
  // 1, 4 and 7 are 1 mod 3; the loop breaks at 7. 2 and 5 are 2 mod 3.
  if (classify(10) != 22)
    return 2;

  std2::expected<int, counted> ok = sum2(1, 2);
  if (!ok.is_ok() || (rel ok).or_panic() != 6)
    return 3;
  std2::expected<int, counted> bad = sum2(1, -5);
  if (!bad.is_err() || (rel bad).err_or_panic().v != -5)
    return 4;
  if (live_count() != 0)
    return 5;

  std2::vector<int> v;
  mut v.push_back(3);
  mut v.push_back(8);
  std2::optional<int> h = half_of_first_even(^const v);
  if (!h.is_some() || (rel h).or_panic() != 4)
    return 6;
  std2::vector<int> odd;
  mut odd.push_back(1);
  if (half_of_first_even(^const odd).is_some())
    return 7;

  std2::vector<std2::optional<counted>> w;
  mut w.push_back(.some(counted(1)));
  mut w.push_back(.some(counted(2)));
  mut w.push_back(.none);
  mut w.push_back(.some(counted(100)));
  if (sum_until_none(rel w) != 3 || live_count() != 0)
    return 8;

  std2::vector<std2::optional<int>> u;
  mut u.push_back(.some(1));
  mut u.push_back(.none);
  mut u.push_back(.some(5));
  if (sum_skipping_none(rel u) != 6)
    return 9;
  return 0;
}

#ifdef ERRORS
int not_a_choice(int x) safe {
  return return? x; // expected-error {{the operand of 'return?' has type 'int', which is not a choice with a [[safety::unwrap]] alternative}}
}

int borrowed(const std2::optional<int>^ o) safe {
  int x = return? *o; // expected-error {{rel operand does not refer to an owned place}} \
                      // expected-note {{an owned place is a local variable or parameter}}
  return x;
}

int returns_int(std2::optional<int> o) safe {
  // The none alternative can't be returned as an int.
  return return? rel o; // expected-error {{'.none' cannot initialize 'int', which is not a choice type}}
}

int mismatched(shape s) safe {
  return match(s) {
    .circle(r) => { r; } // expected-note {{earlier arm of type 'int' is here}}
    .square(a) => { (long)a; } // expected-error {{match arm has type 'long', but an earlier arm has type 'int'}}
    .none => 0;
  };
}

template<class T>
int dependent(T t) safe {
  return return? rel t; // expected-error {{the operand of 'return?' must not have a dependent type}}
}
#endif
