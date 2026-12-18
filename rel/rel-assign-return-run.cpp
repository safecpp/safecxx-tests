// Assigning a prvalue to an object whose type is destroyed in the callee
// relocates it: the old value is destroyed if it is still owned, and the new
// one is memcpy'd in, never through operator=. Returning a local of such a
// type relocates it, so it needs no copy or move constructor.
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
int Destroyed = 0;
int LastDestroyed = 0;

struct res {
  int v;
  explicit res(int v) : v(v) { ++Live; }
  res(const res &) = delete;
  res &operator=(const res &) = delete;
  int take(self) { return self.v; }
  ~res() {
    --Live;
    ++Destroyed;
    LastDestroyed = v;
  }
};

struct pair {
  res a;
  res b;
};

choice opt {
  default none,
  some(res)
};

int sink(res r) { return r.v; }

// The old value is destroyed before the new one arrives.
int assign_owned() {
  res r(1);
  r = res(2);
  check(Destroyed == 1 && LastDestroyed == 1 && Live == 1);
  return r.v;
}

// After 'rel' the old value is gone, so nothing is destroyed.
int assign_after_rel(bool b) {
  res r(1);
  int n = 0;
  if (b)
    n = sink(rel r);
  r = res(3);
  return n + r.v;
}

// A partly relocated object: only the fields still owned are destroyed.
int assign_partial() {
  pair p{res(1), res(2)};
  int n = sink(rel p.a);
  p = pair{res(3), res(4)};
  return n + p.a.v + p.b.v;
}

// A choice is assigned the same way.
int assign_choice() {
  opt o = .some(res(5));
  o = .some(res(6));
  check(Destroyed == 1 && LastDestroyed == 5);
  return match(rel o) {
    .some(x) => sink(rel x);
    .none => 0;
  };
}

int unwrap(opt o) {
  return match(rel o) {
    .some(x) => sink(rel x);
    .none => 0;
  };
}

// Postfix 'rel' at the start of a parenthesized expression.
int postfix_rel_paren() {
  res r(8);
  return (r rel.take());
}

// Returned locals and parameters.
res ret_local(int v) {
  res r(v);
  return r;
}
res ret_param(res r) { return r; }
opt ret_choice(bool b) {
  opt o = .none;
  if (b)
    o = .some(res(9));
  return o;
}
template<class T>
T ret_generic(T x) {
  T y = rel x;
  return y;
}

int main() {
  check(assign_owned() == 2 && Live == 0 && Destroyed == 2);
  Destroyed = 0;

  check(assign_after_rel(true) == 4 && Live == 0 && Destroyed == 2);
  Destroyed = 0;
  check(assign_after_rel(false) == 3 && Live == 0 && Destroyed == 2);
  Destroyed = 0;

  check(assign_partial() == 8 && Live == 0 && Destroyed == 4);
  Destroyed = 0;

  check(assign_choice() == 6 && Live == 0 && Destroyed == 2);
  Destroyed = 0;

  check(postfix_rel_paren() == 8 && Live == 0 && Destroyed == 1);
  Destroyed = 0;

  {
    res r = ret_local(10);
    check(r.v == 10 && Live == 1 && Destroyed == 0);
    res s = ret_param(rel r);
    check(s.v == 10 && Live == 1 && Destroyed == 0);
    res t = ret_generic(rel s);
    check(t.v == 10 && Live == 1 && Destroyed == 0);
  }
  check(Live == 0 && Destroyed == 1);
  Destroyed = 0;

  check(sink(ret_local(11)) == 11 && Live == 0 && Destroyed == 1);
  Destroyed = 0;

  check(unwrap(ret_choice(true)) == 9 && Live == 0 && Destroyed == 1);
  Destroyed = 0;
  check(unwrap(ret_choice(false)) == 0 && Live == 0 && Destroyed == 0);
  return 0;
}
