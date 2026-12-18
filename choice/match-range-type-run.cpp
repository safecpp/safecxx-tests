// Range patterns 'lo..hi', 'lo..=hi', 'lo..', '..hi', '..=hi' test an
// integer against constant bounds; a type pattern '{T}(p)' matches every
// alternative whose payload has type T, binding through whichever is
// active.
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

int classify(int x) {
  return match(x) {
    ..-100 => 1;
    -100..0 => 2;
    0 => 3;
    1..=9 => 4;
    10..100 => 5;
    1000.. => 7;
    _ => 6;
  };
}

int classify_unsigned(unsigned char c) {
  return match(c) {
    ..=9 => 1;
    'a'..='z' => 2;
    200.. => 3;
    _ => 4;
  };
}

constexpr int Low = 5;
template<int Hi>
int in_bounds(int x) {
  return match(x) {
    (Low)..(Hi) => 1;
    _ => 0;
  };
}

choice num {
  small(short),
  wide(long long),
  wide2(long long),
  name(int)
};

// The binding is the payload of whichever 'long long' alternative is
// active.
long long wide_value(num n) {
  return match(n) {
    {long long}(x) => x;
    _ => -1LL;
  };
}

int wide_class(num n) {
  return match(n) {
    {long long}(500 | 1000..2000) => 1;
    {long long}(..0) => 2;
    {long long} => 3;
    {short}(v @ 1..=3) => 10 + v;
    _ => 0;
  };
}

template<class T>
int has_payload(num n) {
  return match(n) {
    {T} => 1;
    _ => 0;
  };
}

// Exhaustive without '_': the type pattern names every 'long long'
// alternative and the other arms the rest.
int all_covered(num n) {
  return match(n) {
    {long long}(_) => 1;
    .small(_) => 2;
    .name(_) => 3;
  };
}

int main() {
  check(classify(-500) == 1);
  check(classify(-100) == 2);
  check(classify(-1) == 2);
  check(classify(0) == 3);
  check(classify(1) == 4);
  check(classify(9) == 4);
  check(classify(10) == 5);
  check(classify(99) == 5);
  check(classify(100) == 6);
  check(classify(999) == 6);
  check(classify(1000) == 7);
  check(classify(2147483647) == 7);

  check(classify_unsigned(0) == 1);
  check(classify_unsigned(9) == 1);
  check(classify_unsigned('a') == 2);
  check(classify_unsigned('z') == 2);
  check(classify_unsigned('A') == 4);
  check(classify_unsigned(200) == 3);
  check(classify_unsigned(255) == 3);

  check(in_bounds<10>(4) == 0);
  check(in_bounds<10>(5) == 1);
  check(in_bounds<10>(9) == 1);
  check(in_bounds<10>(10) == 0);

  check(wide_value(.wide(7)) == 7);
  check(wide_value(.wide2(8)) == 8);
  check(wide_value(.small(9)) == -1);

  check(wide_class(.wide(500)) == 1);
  check(wide_class(.wide2(1999)) == 1);
  check(wide_class(.wide2(2000)) == 3);
  check(wide_class(.wide(-4)) == 2);
  check(wide_class(.small(2)) == 12);
  check(wide_class(.small(4)) == 0);
  check(wide_class(.name(1)) == 0);

  check(has_payload<int>(.name(1)) == 1);
  check(has_payload<int>(.small(1)) == 0);
  check(has_payload<short>(.small(1)) == 1);

  check(all_covered(.wide2(1)) == 1);
  check(all_covered(.small(1)) == 2);
  check(all_covered(.name(1)) == 3);
  return 0;
}
