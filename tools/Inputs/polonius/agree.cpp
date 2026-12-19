// Functions the fork and Polonius both accept or both reject.
#feature on safety

void bump(int^ x) safe { *x += 1; }

int accepted() safe {
  int x = 1;
  int^ m = ^x;
  *m = 2;
  const int^ r = ^const x;
  return *r + x;
}

int conflict() safe {
  int x = 1;
  const int^ r = ^const x;
  x = 2;
  return *r;
}

int out_of_scope() safe {
  const int^ r;
  {
    int y = 3;
    r = ^const y;
  }
  return *r;
}

auto pick/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  return y;
}

// Accepted by Polonius, rejected by an NLL checker (NLL problem case 3: a
// borrow returned on one path stays live on the other).
auto get_or_insert/(a)(int^/a slot, bool have) safe -> int^/a {
  int^ r = ^*slot;
  if (have)
    return r;
  *slot = 0;
  return ^*slot;
}
