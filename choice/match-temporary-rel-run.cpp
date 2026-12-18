// A match whose operand is a temporary owns that temporary. An arm may
// relocate or drop a binding out of it; the temporary is then destroyed at
// the end of the full-expression only if no arm ended its payload.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

int Live = 0;
int Destroyed = 0;

struct res {
  int v;
  explicit res(int v) : v(v) { ++Live; }
  res(const res &) = delete;
  ~res() {
    --Live;
    ++Destroyed;
  }
};

choice opt {
  default none,
  some(res)
};

opt make(bool b) {
  if (b)
    return .some(res(7));
  return .none;
}

int sink(res r) { return r.v; }

// Relocated local operand.
int from_rel_local(bool b) {
  opt o = make(b);
  return match(rel o) {
    .some(x) => sink(rel x);
    .none => 0;
  };
}

// Call result operand.
int from_call(bool b) {
  return match(make(b)) {
    .some(x) => sink(rel x);
    .none => 0;
  };
}

// An arm that leaves the payload in place.
int read_only(bool b) {
  return match(make(b)) {
    .some(x) => x.v;
    .none => 0;
  };
}

// A dropped payload.
void dropped(bool b) {
  match(make(b)) {
    .some(x) => drp x;
    .none => (void)0;
  };
}

int main() {
  check(from_rel_local(true) == 7 && Live == 0 && Destroyed == 1);
  Destroyed = 0;
  check(from_rel_local(false) == 0 && Live == 0 && Destroyed == 0);

  check(from_call(true) == 7 && Live == 0 && Destroyed == 1);
  Destroyed = 0;
  check(from_call(false) == 0 && Live == 0 && Destroyed == 0);

  check(read_only(true) == 7 && Live == 0 && Destroyed == 1);
  Destroyed = 0;

  dropped(true);
  check(Live == 0 && Destroyed == 1);
  Destroyed = 0;
  dropped(false);
  check(Live == 0 && Destroyed == 0);
  Destroyed = 0;
  return 0;
}
