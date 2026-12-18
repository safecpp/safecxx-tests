// Runs match expressions: tag and value tests, guards, or-patterns, nested
// patterns, bindings that alias the payload (including through a reference
// payload and as an lvalue result), aggregate and void results, concise
// matches, and the destruction of a temporary operand at the end of its
// full-expression.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 -g %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

struct Pair { int first; int second; };

choice C {
  default a,
  b(int),
  d(int),
  p(Pair),
  c(bool),
};

int classify(C c) {
  return match(c) {
    .a => 1;
    .b(x) if x > 10 => 2;
    .b(1 | 2) => 3;
    .b(x) => 100 + x;
    .d(_) => 4;
    .p(q) => q.first * 10 + q.second;
    .c(true) => 5;
    .c(false) => 6;
  };
}

int either(C c) {
  return match(c) {
    .b(x) | .d(x) => x;
    _ => -1;
  };
}

bool is_b(C c) { return match(c; .b(_)); }
bool is_big_b(C c) { return match(c; .b(x) if x > 10); }

// The result is the payload itself.
int &payload(C &c, int &other) {
  return match(mut c) -> int & {
    .b(x) => mut x;
    _ => other;
  };
}

Pair to_pair(C c) {
  return match(c) -> Pair {
    .p(q) => q;
    .b(x) => Pair{x, x};
    _ => Pair{0, 0};
  };
}

void count(C c, int *n) {
  match(c) {
    .b(x) => (void)(*n += x);
    _ => (void)(*n += 1000);
  };
}

choice N {
  x(C),
  y,
};

int nested(N n) {
  return match(n) {
    .x(.b(v)) => v;
    .x(inner @ .p) => classify(inner);
    .x(_) => -2;
    .y => -3;
  };
}

choice R {
  r(int &),
};

void through_reference(R r) {
  match(r) {
    .r(x) => (void)(x = 5);
  };
}

int Destroyed = 0;
struct Tracked {
  int v;
  ~Tracked() { ++Destroyed; }
};

choice T {
  default none,
  t(Tracked),
};

T make(int v) { return .t(Tracked{v}); }

int temporary(bool take) {
  int before = Destroyed;
  int v = take ? match(make(7)) { .t(x) => x.v; _ => 0; } : 0;
  // The operand was destroyed at the end of the full-expression, and only
  // if it was evaluated.
  check(Destroyed == before + (take ? 1 : 0));
  return v;
}

int main() {
  check(classify(.a) == 1);
  check(classify(.b(11)) == 2);
  check(classify(.b(2)) == 3);
  check(classify(.b(5)) == 105);
  check(classify(.d(9)) == 4);
  check(classify(.p(Pair{3, 4})) == 34);
  check(classify(.c(true)) == 5);
  check(classify(.c(false)) == 6);

  check(either(.b(8)) == 8);
  check(either(.d(9)) == 9);
  check(either(.a) == -1);

  check(is_b(.b(0)));
  check(!is_b(.a));
  check(is_big_b(.b(11)));
  check(!is_big_b(.b(1)));
  check(!is_big_b(.d(11)));

  C c = .b(1);
  int other = 0;
  payload(mut c, mut other) = 42;
  check(match(c) { .b(x) => x; _ => 0; } == 42);
  C a = .a;
  payload(mut a, mut other) = 9;
  check(other == 9);

  Pair q = to_pair(.p(Pair{1, 2}));
  check(q.first == 1 && q.second == 2);
  q = to_pair(.b(6));
  check(q.first == 6 && q.second == 6);

  int n = 0;
  count(.b(3), &n);
  count(.a, &n);
  check(n == 1003);

  check(nested(.x(.b(12))) == 12);
  check(nested(.x(.p(Pair{2, 5}))) == 25);
  check(nested(.x(.a)) == -2);
  check(nested(.y) == -3);

  int target = 0;
  through_reference(R::r(mut target));
  check(target == 5);

  check(temporary(true) == 7);
  check(temporary(false) == 0);

  for (int i = 0; i < 3; ++i)
    check(match(make(i)) { .t(x) => x.v; _ => -1; } == i);

  _Complex double z1 = 1.0, z2 = 2.0;
  _Complex double z = match(C::b(1)) { .b(x) if x > 0 => z1; _ => z2; };
  check(__real__ z == 1.0 && __imag__ z == 0.0);
  z = match(C::a()) { .b(x) => z1; _ => z2; };
  check(__real__ z == 2.0);
  return 0;
}
