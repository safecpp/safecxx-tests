// The temporaries of a match arm are destroyed at the end of the arm, and
// those of a guard at the end of the guard. The value of the match lives as
// long as the temporaries around the match.
// REQUIRES: safecxx, asan
// RUN: %safecxx -std=c++20 -g -fsanitize=address,undefined -fno-sanitize-recover=undefined %s -lstdc++ -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -O2 %s -lstdc++ -o %t.opt.exe
// RUN: %t.opt.exe

#include <cstdio>
#include <cstdlib>

int alive = 0;

// A class outside the dialect, passed by value to a function outside it: the
// caller destroys the argument.
struct legacy {
  int* p;
  explicit legacy(int v) : p(new int(v)) { ++alive; }
  legacy(const legacy& o) : p(new int(*o.p)) { ++alive; }
  ~legacy() { --alive; *p = -1; delete p; }
};
int take_legacy(legacy l, int n) { return *l.p * 10 + n; }

#feature on safety

#define CHECK(...) \
  do { unsafe { if (!(__VA_ARGS__)) { std::fprintf(stderr, "%d: %s\n", __LINE__, #__VA_ARGS__); std::abort(); } } } while (0)

struct temp {
  int* unsafe p;
  explicit temp(int v) safe : p(new int(v)) { unsafe { ++alive; } }
  temp(const temp&) = delete;
  ~temp() safe { unsafe { --alive; *p = -1; delete p; } }
  const int^ get(const self^) safe { return ^*self->p; }
  int value(const self^) safe { return *self->p; }
};

int living() safe { unsafe { return alive; } }
int pair(int a, int b) safe { return a * 10 + b; }

// The arm's temporary is gone when the next argument is evaluated.
int scalar(int c) safe {
  return pair(match(c) { 0 => temp(3).value(); 1 => *temp(4).get(); _ => 7; }, living());
}

int guarded(int c) safe {
  return match(c) {
    x if (temp(x).value() == 5) => living() * 10 + temp(6).value();
    x if (temp(x).value() == 4 && living() == 1) => 8;
    _ => living() + 9;
  };
}

int holding(int c) safe {
  return pair(match(c) { rel x if (x > 100) => temp(x).value(); _ => temp(2).value(); }, living());
}

int closure(int c) safe {
  return match(c) { 0 => [&]() safe { return c + 1; }(); _ => 9; };
}

void nothing(int c, int^ seen) safe {
  match(c) { 0 => void(*seen = temp(3).value() + living()); _ => void(*seen = living()); };
}

// The match's own value is a temporary of the whole expression.
int value(int c) safe {
  return pair(match(c) { 0 => temp(temp(3).value()); _ => temp(4); }.value(), living());
}

void unused(int c) safe {
  match(c) { 0 => temp(3); _ => temp(4); };
  CHECK(living() == 0);
}

int named(int c) safe {
  temp t = match(c) { 0 => temp(temp(3).value()); _ => temp(4); };
  return pair(t.value(), living());
}

int nested(int c) safe {
  return pair(match(c) {
    0 => match(temp(5).value()) { 5 => temp(6).value() + living(); _ => 0; };
    _ => 1;
  }, living());
}

bool choose(int c, bool b) safe {
  return b && match(c) { 0 => temp(3).value() == 3; _ => temp(4).value() == 3; };
}

int argument(int c) safe {
  unsafe { return take_legacy(match(c) { 0 => legacy(3); _ => legacy(4); }, living()); }
}

int main() safe {
  CHECK(scalar(0) == 30);
  CHECK(scalar(1) == 40);
  CHECK(scalar(2) == 70);
  CHECK(guarded(5) == 6);
  CHECK(guarded(4) == 8);
  CHECK(guarded(1) == 9);
  CHECK(holding(101) == 1010);
  CHECK(holding(1) == 20);
  CHECK(closure(0) == 1);
  int seen = 0;
  nothing(0, ^seen);
  CHECK(seen == 4);
  nothing(1, ^seen);
  CHECK(seen == 0);
  CHECK(value(0) == 31);
  CHECK(value(1) == 41);
  unused(0);
  unused(1);
  CHECK(named(0) == 31);
  CHECK(named(1) == 41);
  CHECK(nested(0) == 80);
  CHECK(choose(0, true));
  CHECK(!choose(1, true));
  CHECK(!choose(0, false));
  CHECK(argument(0) == 31);
  CHECK(argument(1) == 41);
  CHECK(living() == 0);
}
