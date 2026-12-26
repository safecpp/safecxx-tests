// The examples of spec/std2-guide/random.md. Each function between an
// '// example:' line and the next is shown there without its first and last
// lines; the sections named 'setup' are shown whole.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 %s -lstdc++ -o %t && %t

#feature on safety
#include <std2.h>
#include <cassert>

using namespace std2;

// example: random_engine
void make_engine() safe {
  random_engine from_system;
  random_engine a(42);
  random_engine b(42);
  assert(mut a.next() == mut b.next());  // the same seed, the same numbers
  int side = mut from_system.uniform(1, 6);
  assert(side >= 1 && side <= 6);
}

// example: next
void next() safe {
  random_engine rng(1);
  std::uint64_t first = mut rng.next();
  std::uint64_t second = mut rng.next();
  assert(first != second);
}

// example: uniform
void uniform() safe {
  random_engine rng(1);
  for (int i = 0; i < 100; ++i) {
    int side = mut rng.uniform(1, 6);
    assert(side >= 1 && side <= 6);
    double angle = mut rng.uniform(0.0, 360.0);
    assert(angle >= 0 && angle < 360);
    double part = mut rng.uniform();
    assert(part >= 0 && part < 1);
  }
}

// example: chance
void chance() safe {
  random_engine rng(1);
  int heads = 0;
  for (int i = 0; i < 1000; ++i)
    if (mut rng.chance(0.5)) ++heads;
  assert(heads > 400 && heads < 600);
  assert(!mut rng.chance(0) && mut rng.chance(1));
}

// example: fill_bytes
void fill_bytes() safe {
  random_engine rng(1);
  vector<unsigned char> bytes;
  mut bytes.resize(100, 0);
  mut rng.fill_bytes(mut bytes.slice());
  int zeros = 0;
  for (const unsigned char^ b : bytes)
    if (*b == 0) ++zeros;
  assert(zeros < 10);  // hardly any byte is still 0
}
// end

int main() {
  make_engine(); next(); uniform(); chance(); fill_bytes();
}
