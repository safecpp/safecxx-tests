// An 'unsafe' match arm runs as the same arm without it, and is read back
// from a precompiled header.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch -o %t.pch %s
// RUN: %safecxx -std=c++20 -Xclang -include-pch -Xclang %t.pch %s -lstdc++ -o %t.exe
// RUN: %t.exe

#feature on safety

#ifndef HEADER
#define HEADER

inline int legacy(int x) { return x * 10; }

inline int pick(int x, const int* p) safe {
  int r = match (x) {
    0 => unsafe *p;
    1 => unsafe { int y = *p; legacy(y); }
    2 => unsafe return legacy(x);
    _ => -1;
  };
  return r + 1;
}

template <class T> T load(const T* p, bool b) safe {
  return match (b) { true => unsafe *p; false => T(); };
}

#else

int main() {
  int v = 7;
  if (pick(0, &v) != 8) return 1;
  if (pick(1, &v) != 71) return 2;
  if (pick(2, &v) != 20) return 3;
  if (pick(3, &v) != 0) return 4;
  if (load(&v, true) != 7 || load(&v, false) != 0) return 5;
}

#endif
