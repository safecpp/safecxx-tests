// Runs match arms with binding modes: '^x' and '&x' write through to the
// payload, 'cpy x' writes to a copy; a binding of its own is initialized
// after the arm's test, is seen by the guard, and is destroyed when the arm
// is left, whether the guard fails or the arm's expression is done (also
// for arms whose values are joined into a scalar, complex or lvalue
// result).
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

choice C {
  default a,
  b(int),
};

int payload(C c) { return match(c) { .b(x) => x; _ => -1; }; }

void write_borrow(C^ c) { match(*c) { .b(^x) => (void)(*x = 7); _ => (void)0; }; }
void write_ref(C^ c) { match(*c) { .b(&x) => (void)(x = 8); _ => (void)0; }; }
int write_copy(C^ c) {
  return match(*c) { .b(cpy x) => (x = 9) + 0; _ => 0; };
}

int Live = 0;
int Destroyed = 0;
struct Tracked {
  int v;
  Tracked(int v) : v(v) { ++Live; }
  Tracked(const Tracked &o) : v(o.v) { ++Live; }
  ~Tracked() { --Live; ++Destroyed; }
};

choice T {
  default none,
  t(Tracked),
};

// The copy is destroyed when the guard fails and when the arm is done.
int guarded(T t) {
  return match(t) {
    .t(cpy x) if x.v > 10 => x.v * 2;
    .t(cpy x) => x.v;
    .none => -1;
  };
}

_Complex double as_complex(T t) {
  return match(t) -> _Complex double {
    .t(cpy x) if x.v > 0 => x.v;
    _ => 0.0;
  };
}

int Global = 0;
int &as_lvalue(T t) {
  return match(t) -> int & {
    .t(cpy x) if x.v > 0 => mut Global;
    _ => mut Global;
  };
}

int shared(const T^ t) {
  return match(*t) {
    .t(^const x) => x->v;
    _ => 0;
  };
}

int main() {
  C c = .b(1);
  write_borrow(^c);
  check(payload(c) == 7);
  write_ref(^c);
  check(payload(c) == 8);
  check(write_copy(^c) == 9);
  check(payload(c) == 8);

  {
    T t = .t(Tracked(5));
    int before = Destroyed;
    check(guarded(cpy t) == 5);
    // Two copies (one per arm tried) and the by-value parameter.
    check(Destroyed == before + 3);
    T u = .t(Tracked(20));
    before = Destroyed;
    check(guarded(cpy u) == 40);
    check(Destroyed == before + 2);
    check(__real__ as_complex(cpy t) == 5.0);
    as_lvalue(cpy t) = 3;
    check(Global == 3);
    check(shared(^const t) == 5);
  }
  check(Live == 0);
  return 0;
}
