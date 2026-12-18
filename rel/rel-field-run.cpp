// Relocation and drop of member subobjects: `rel x.m` and `drp x.m` end the
// ownership of one member of a local variable or callee-destroyed parameter.
// At the end of its scope x is then destroyed member by member, in reverse
// declaration order, skipping each member a drop flag records as ended.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

int Live = 0;
int Order = 0;

struct res {
  int v;
  explicit res(int v) : v(v) { ++Live; }
  res(const res &) = delete;
  ~res() {
    --Live;
    Order = Order * 10 + v;
  }
};

struct two {
  res a;
  int n;
  res b;
  two(int x, int y) : a(x), n(0), b(y) {}
};

struct nest {
  two t;
  res c;
  nest() : t(1, 2), c(3) {}
};

int sink(res r) { return r.v; }

void rel_first(bool b) {
  two x(1, 2);
  if (b)
    sink(rel x.a);
}

void drop_second() {
  two x(1, 2);
  drp x.b;
  check(Live == 1);
}

void rel_nested(bool b) {
  nest x;
  if (b)
    sink(rel x.t.b);
}

void rel_both() {
  two x(1, 2);
  sink(rel x.b);
  sink(rel x.a);
  check(Live == 0);
}

void rel_tuple(bool b) {
  (res, res) t { res(1), res(2) };
  if (b)
    sink(rel t.0);
}

void rel_param(two x) {
  sink(rel x.a);
}

int main() {
  // Unrelocated: b then a, as the implicit destructor does.
  rel_first(false);
  check(Live == 0 && Order == 21);
  Order = 0;
  rel_first(true);
  check(Live == 0 && Order == 12);
  Order = 0;

  drop_second();
  check(Live == 0 && Order == 21);
  Order = 0;

  rel_nested(false);
  check(Live == 0 && Order == 321);
  Order = 0;
  rel_nested(true);
  check(Live == 0 && Order == 231);
  Order = 0;

  rel_both();
  check(Live == 0 && Order == 21);
  Order = 0;

  rel_tuple(false);
  check(Live == 0 && Order == 21);
  Order = 0;
  rel_tuple(true);
  check(Live == 0 && Order == 12);
  Order = 0;

  rel_param(two(1, 2));
  check(Live == 0 && Order == 12);
  return 0;
}
