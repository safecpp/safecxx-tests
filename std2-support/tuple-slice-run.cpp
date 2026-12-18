// Runs Circle's tuple and array slices, 'x.[b:e]': a pack of the elements
// from b up to e, expanded with '...' in call arguments, braced and tuple
// initializers and folds. A negative bound counts from one past the end.
// Outside a template the slice of a known tuple expands at once; in a
// template (std2::thread's 'mut tup.0 rel.(rel tup.1.[:] ...)') when it is
// instantiated. 'f rel.(args)' calls the relocated f.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

extern "C" void abort();
static void check(bool OK) safe {
  if (!OK)
    unsafe { abort(); }
}

static int add2(int a, int b) safe { return a + b; }
static int add3(int a, int b, int c) safe { return a + b + c; }
static int sub(int a, int b) safe { return a - b; }

struct Mul {
  int operator()(self, int a, int b) safe { return a * b; }
};

// As std2::thread::call: relocates the callable and each argument out of
// the tuple.
template<class F, class... Args>
static int call((F, (Args...,)) tup) safe {
  return mut tup.0 rel.(rel tup.1.[:] ...);
}

// Dependent bounds, expanded by a fold.
template<int B, int E, class T>
static int sum(T t) safe {
  return (0 + ... + t.[B:E]);
}

// The tuple type depends on the template, the slice is the whole tuple.
template<class T>
static int add_all(T t) safe {
  return add2(t.[:] ...);
}

int main() safe {
  (int, int) t2 { 3, 4 };
  check(add2(t2.[:] ...) == 7);

  (int, int, int) t3 { 1, 2, 3 };
  check(add2(t3.[1:] ...) == 5);
  check(add2(t3.[:2] ...) == 3);
  check(sub(t3.[1:] ...) == -1);
  check(add3(t3.[:-1] ...) == 6);
  check(add2(t3.[-3:] ...) == 5);
  check(add2(t3.[0:-2] ...) == 3);

  // The pattern may do more than name the element.
  check(add2((t2.[:] * 2) ...) == 14);
  check(add3(t3.[:] + 1 ...) == 9);

  [int; 3] a { 5, 6, 7 };
  check(add2(a.[1:] ...) == 13);
  check(add3(a.[:] ...) == 18);

  // Braced and tuple initializers.
  (int, int) u { t3.[1:] ... };
  check(u.0 == 2 && u.1 == 3);
  auto v = (t3.[:2] ...);
  check(v.0 == 1 && v.1 == 2);
  auto w = (0, t3.[1:] ..., 9);
  check(w.0 == 0 && w.1 == 2 && w.2 == 3 && w.3 == 9);

  // Folds.
  check((t3.[:] + ...) == 6);
  check((0 + ... + t3.[2:2]) == 0);

  // Templates.
  check(call((Mul{}, (5, 6))) == 30);
  check(sum<1, -1>(t3) == 5);
  check(sum<0, 1>(t3) == 1);
  check(add_all((20, 22)) == 42);

  // Each element is relocated out of the tuple on its own.
  (int, int) r { 1, 2 };
  check(add2(rel r.[:] ...) == 3);

  // 'x rel.(args)' calls the relocated x.
  Mul m { };
  check(m rel.(6, 7) == 42);
  return 0;
}
