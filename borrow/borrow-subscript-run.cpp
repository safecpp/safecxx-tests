// Runs subscripts through borrows and overloaded '[]' / '*' that return
// borrows (see borrow-subscript.cpp): writes through 'm[i]', '(^v)[i]' and
// 's[i]' reach the original objects.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe

#feature on safety

struct V {
  int a[4];
  int^ operator[](self^, unsigned i) safe { return ^self->a[i]; }
  const int^ operator[](const self^, unsigned i) safe { return ^self->a[i]; }
  const int^ operator*(const self^) safe { return ^self->a[0]; }
};

void fill(V^ m, [int; 4]^ s) safe {
  m[1] = 11;
  s[2] = 22;
}

template<class T>
void fill_t(T^ m) safe {
  m[3] = 33;
}

int main() safe {
  V v{};
  [int; 4] s{};
  fill(^v, ^s);
  fill_t(^v);
  (^v)[0] = 5;
  mut v[2] = 7;
  const V^ k = ^const v;
  int sum = k[0] + k[1] + k[2] + k[3] + **k;
  if (sum != 5 + 11 + 7 + 33 + 5)
    return 1;
  if (s[2] != 22)
    return 2;
  return 0;
}
