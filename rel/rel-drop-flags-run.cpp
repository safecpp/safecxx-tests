// Relocation and drop of objects with non-trivial destructors, as in Circle
// 226: `rel x` copies x's bytes (no constructor runs, even when the class
// can't be copied or moved) and `drp x` destroys x now. Either way x's
// destructor no longer runs at the end of its scope: a drop flag records
// whether x still owns its value. Parameters of a class defined with safety
// on are destroyed by the callee, so a function can relocate or drop them.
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
int Dtors = 0;

struct res {
  int v;
  explicit res(int v) : v(v) { ++Live; }
  res(const res &) = delete;
  ~res() {
    --Live;
    ++Dtors;
  }
};

// The callee destroys its parameter.
int sink(res r) { return r.v; }

void drop_param(res r, bool b) {
  if (b)
    drp r;
}

res pass(res r) { return rel r; }

int cond_rel(bool b) {
  res x(1);
  int v = 0;
  if (b)
    v = sink(rel x);
  return v;
}

void loop_rel() {
  for (int i = 0; i < 4; ++i) {
    res x(i);
    if (i & 1)
      sink(rel x);
  }
}

void drop_local() {
  res x(5);
  drp x;
  check(Live == 0);
}

// Relocating the active payload of a choice leaves it nothing to destroy.
choice either {
  left(res),
  right(int),
};

res take_left(either e, int v) {
  return match(e) -> res {
    .left(x) => rel x;
    .right(i) => res(v + i);
  };
}

res relocate_local(int v) {
  res x(v);
  res y = rel x;
  return rel y;
}

int main() {
  check(sink(res(3)) == 3);
  check(Live == 0 && Dtors == 1);

  drop_param(res(4), true);
  check(Live == 0 && Dtors == 2);
  drop_param(res(4), false);
  check(Live == 0 && Dtors == 3);

  {
    res r = pass(res(6));
    check(r.v == 6 && Live == 1 && Dtors == 3);
  }
  check(Live == 0 && Dtors == 4);

  check(cond_rel(true) == 1);
  check(Live == 0 && Dtors == 5);
  check(cond_rel(false) == 0);
  check(Live == 0 && Dtors == 6);

  loop_rel();
  check(Live == 0 && Dtors == 10);

  drop_local();
  check(Dtors == 11);

  {
    res r = relocate_local(7);
    check(r.v == 7 && Live == 1 && Dtors == 11);
  }
  check(Live == 0 && Dtors == 12);

  {
    res r = take_left(.left(res(8)), 0);
    check(r.v == 8 && Live == 1 && Dtors == 12);
  }
  check(Live == 0 && Dtors == 13);
  {
    res r = take_left(.right(2), 7);
    check(r.v == 9 && Live == 1 && Dtors == 13);
  }
  check(Live == 0 && Dtors == 14);
  return 0;
}
