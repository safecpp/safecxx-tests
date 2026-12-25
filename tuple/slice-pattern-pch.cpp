// Rest patterns, and matches on slices that a template checked before it was
// instantiated, survive a precompiled header; the dump shows them.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/pattern.pch
// RUN: %safecxx -std=c++20 -S -emit-llvm -o /dev/null -Xclang -include-pch -Xclang %t/pattern.pch %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/pattern.pch \
// RUN:   -Xclang -ast-print %s | FileCheck %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump -x c++ -DDUMP %s \
// RUN:   | FileCheck --check-prefix=DUMP %s

#if !defined(HEADER) || defined(DUMP)
#define HEADER
#feature on safety

inline int last(const [int; dyn]^ s) safe {
  return match(*s) {
    [.., x] => x;
    [] => 0;
  };
}
template<class T> int count(const T^ s) safe {
  return match(*s) {
    [_, ^rest @ .., _] => (int)(*rest)~length;
    _ => -1;
  };
}
// CHECK: [.., x] =>
// CHECK: [_, ^rest @ .., _] =>
// DUMP: Pattern {{.*}}rest

#else
#feature on safety

int use(const [int; dyn]^ s, const [char; 5]^ a) safe {
  return last(s) + count(s) + count(a);
}
#endif
