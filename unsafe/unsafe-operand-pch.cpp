// Conditions and mem-initializers marked 'unsafe' in templates keep the mark
// through a precompiled header: instantiating them in a safe context is
// accepted, while the unmarked forms are diagnosed at the template.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/operand.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note -Xclang -include-pch -Xclang %t/operand.pch %s

#ifndef HEADER
#define HEADER

#feature on safety

template<class T> T legacy();

template<class T> void marked() safe {
  if (unsafe legacy<T>()) { }
  if (unsafe T b = legacy<T>()) { }
  while (unsafe legacy<T>()) { }
  while (unsafe T b = legacy<T>()) { }
  for (; unsafe legacy<T>();) { }
  switch (unsafe legacy<T>()) { default: break; }
}

template<class T> struct Marked {
  Marked() safe : unsafe t(legacy<T>()) { }
  T t;
};

template<class T> void unmarked() safe {
  if (legacy<T>()) { }
}

template<class T> struct Unmarked {
  Unmarked() safe : t(legacy<T>()) { }
  T t;
};

#else
#feature on safety

void use() safe {
  marked<int>();
  Marked<int> m;
  unmarked<int>();
  Unmarked<int> u;
}

// expected-error-re@32 {{{{.*}}unsafe{{.*}}}}
// expected-error-re@36 {{{{.*}}unsafe{{.*}}}}

#endif
