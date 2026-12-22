// Formatting dialect code with the LLVM style leaves this file as it is: it is
// written the way clang-format lays the dialect out. It also compiles, so the
// layout is known to be valid.
// REQUIRES: safecxx, clang-format
// RUN: %clang_format --style=LLVM %s | diff -u %s -
// RUN: %safecxx -std=c++20 -fsyntax-only %s
// The same code with its layout spoiled comes out as this file:
// RUN: %clang_format --style=LLVM %S/Inputs/dialect-unformatted.cpp \
// RUN:   | sed -n '/^#include <cstddef>/,$p' > %t.out
// RUN: sed -n '/^#include <cstddef>/,$p' %s | diff -u - %t.out

#include <cstddef>

// Before the feature is on, ^ and / are only operators.
inline int legacy(int a, int b) { return a ^ b / 2; }

#feature on safety
#include <std2.h>

// A choice is laid out as an enumeration is.
choice shape {
  empty,
  circle(double),
  square(double),
};

// Lifetime parameters and arguments bind to the name before them.
struct holder/(a) {
  const int^/a value;
  std2::str/a name;
};

struct node/(a) {
  int v;
  const node/a^/a next;
};

interface named {
  int id(const self^) safe;
  static int count() safe;
};

struct widget {
  int n;
  int get(const self^) noexcept safe { return self->n; }
  void set(self^, int n) noexcept safe { self->n = n; }
};

impl widget : named {
  int id(const self^) safe override { return self->n; }
  static int count() safe override { return 2; }
};

template <class T> int id_or_zero(const T^ t) safe {
  if constexpr (impl<T, named>)
    return t.named::id();
  else
    return 0;
}

// A borrow declarator binds to its type; a borrow expression to its operand.
auto pick/(a, b where b : a)(const int^/a x, const int^/b y, bool f) safe
    -> const int^/a {
  return f ? x : y;
}

int borrow_of_borrow(int^^ p) safe { return **p; }

double area(shape s) safe {
  return match (s) -> double {
    .empty => 0.0;
    .circle(r) => 3.0 * r * r;
    .square(w) => w * w;
  };
}

std2::optional<int> first(const [int; dyn]^ s, bool empty) safe {
  if (empty)
    return .none;
  return .some(s[0]);
}

int sum(std2::vector<int> v) safe {
  int total = 0;
  for (int x : v)
    total += x;
  return total;
}

int borrows() safe {
  int x = 1;
  int^ m = ^mut x;
  mut *m = 2;
  const int^ r = ^const x;
  int y = *r ^ 3;
  [int; 3] a{1, 2, 3};
  mut a[0] = y / 2;
  const [int; dyn]^ s = ^const a;
  std2::vector<int> v{};
  mut v.push_back(x);
  std2::vector<const int^> refs{};
  mut refs.push_back(^const y);
  int n = match (first(s, false)) -> int {
    .some(k) => k;
    .none => -1;
  };
  int z = sum(rel v);
  int w = cpy z;
  unsafe {
    int *p = &w;
    *p = 4;
  }
  return n + z + w;
}

std2::expected<int, int> parse(int c) safe {
  if (c < 0)
    return .err(c);
  return .ok(c);
}

// `unsafe` before an expression is not an operand of `*` or `-`.
int unsafe_forms(int x, int *p) safe {
  if (unsafe *p > 1)
    return 1;
  return match (x) {
    0 => unsafe *p;
    1 => unsafe -*p;
    2 => unsafe {
      int y = *p;
      y;
    }
    3 => unsafe return *p;
    _ => 4;
  };
}
