// A by-value parameter of a class defined without safety (such as a
// std::string) is destroyed by the caller, as in standard C++. `rel` and
// `drp` of such a parameter move from it with its move constructor instead
// of relocating it; the caller then destroys the moved-from object.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

extern "C" void abort();
static void check(bool OK) {
  if (!OK)
    abort();
}

int Live = 0;
int Moves = 0;
int Dtors = 0;

// Owns a resource while v is non-zero.
struct legacy {
  int v;
  explicit legacy(int v) : v(v) { ++Live; }
  legacy(legacy &&o) : v(o.v) {
    o.v = 0;
    ++Moves;
  }
  ~legacy() {
    ++Dtors;
    if (v)
      --Live;
  }
};

#feature on safety

legacy pass(legacy l) { return rel l; }

void drop(legacy l) { drp l; }

void discard(legacy l) { rel l; }

int main() {
  {
    legacy r = pass(legacy(3));
    check(r.v == 3 && Live == 1 && Moves >= 1);
  }
  check(Live == 0);

  Dtors = 0;
  drop(legacy(4));
  // The moved-to temporary and the caller's moved-from argument.
  check(Live == 0 && Dtors == 2);

  Dtors = 0;
  discard(legacy(5));
  check(Live == 0 && Dtors == 2);
  return 0;
}
