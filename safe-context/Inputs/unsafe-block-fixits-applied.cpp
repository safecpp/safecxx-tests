// unsafe-block-fixits.cpp with its fix-its applied, and the statements
// without one wrapped by hand.
#feature on safety

int legacy(int x);

int deref(int* p) safe {
  unsafe { int x = *p + *p; }
  unsafe { x = x + *p; }
  if (unsafe *p)
    unsafe { x = legacy(x); }
  unsafe { return legacy(x); }
}

// The conditions 'unsafe' can be written before, and the bodies of loops
// without braces. A condition gets one note for its two operations.
int loops(int* p, int n) safe {
  int sum = 0;
  while (unsafe *p > *p)
    ++sum;
  for (int i = 0; unsafe i < *p; ++i)
    unsafe { sum += p[i]; }
  switch (unsafe *p) {
  case 0:
    unsafe { sum = *p; }
    break;
  default:
    break;
  }
  if (n)
    sum = 0;
  else
    unsafe { sum = *p; }
  return sum;
}

// A mem-initializer, of a member or of a base, takes 'unsafe' before it.
struct Base {
  int b;
  Base(int v) safe : b(v) {}
};
struct Holder : Base {
  int first;
  int second;
  Holder(const int* p) safe
      : unsafe Base(*p),
        unsafe first(*p + *p),
        second(0) {}
};

// A statement that is the whole of a macro call is wrapped where the call is
// written. One that is part of a macro's expansion has no fix-it, and is
// wrapped by hand here.
#define CHECK_NONZERO(e) ((e) ? (void)0 : (void)legacy(0))
#define READ_INTO(x, p) x = *p; (void)x
void macros(int* p) safe {
  unsafe { CHECK_NONZERO(*p); }
  int x = 0;
  unsafe { READ_INTO(x, p); }
}

// No fix-it: the first and third clause of a 'for', a condition after an
// init-statement or one that declares a variable, and the condition of a
// 'do', which take no 'unsafe'. Their statements are wrapped by hand here.
int none(int* p) safe {
  int sum = 0;
  unsafe { for (sum = *p; sum < 3; sum += *p) {} }
  unsafe { if (int v = 0; *p > v) {} }
  unsafe { if (int v = *p) {} }
  unsafe { do { ++sum; } while (*p > sum); }
  return sum;
}

// 'mut', 'cpy' and 'rel' before an expression are not part of it for the
// compiler, and 'unsafe' goes before them.
struct Counter {
  int n = 0;
  void bump();
  bool positive();
};
void keywords(Counter c) safe {
  unsafe { mut c.bump(); }
  if (unsafe mut c.positive())
    unsafe { mut c.bump(); }
}
