// Runs tuple expressions: building, reading and assigning elements, nested
// tuples, tuples of packs, structured bindings and tuples passed and
// returned by value.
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

static (int, double) divmod(int a, int b) {
  return (a / b, (double)(a % b));
}

static int first((int, (char, long)) t) { return t.0 + t.1.0 + (int)t.1.1; }

template<class... Ts>
static auto pack(Ts... ts) { return (ts..., ); }

int main() {
  (int, double) q = divmod(17, 5);
  check(q.0 == 3);
  check(q.1 == 2.0);

  mut q.0 = 40;
  check(q.0 == 40);

  check(first((1, ('\x02', 3L))) == 6);

  auto p = pack(1, 2u, 'z');
  check(p.2 == 'z');
  check(p.1 == 2u);

  auto [a, b] = divmod(9, 4);
  check(a == 2);
  check(b == 1.0);

  int x = 5;
  auto t = (x, (x, x));
  mut x = 6;
  check(t.1.1 == 5);
  return 0;
}
