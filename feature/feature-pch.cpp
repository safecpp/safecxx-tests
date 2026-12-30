// The #feature state of a precompiled header is stored in it. Templates from
// the header are instantiated with the header's state, even from a file where
// safety is off: the safe-context checks and runtime checks of their bodies
// apply, and the file's own code keeps plain C++ meaning.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/feature.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify \
// RUN:   -Xclang -include-pch -Xclang %t/feature.pch %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - -DCODEGEN \
// RUN:   -Xclang -include-pch -Xclang %t/feature.pch %s | FileCheck %s

#ifndef HEADER
#define HEADER
#feature on safety

using size_t = decltype(sizeof 0);

template<class T>
T deref(T* p) safe {
  return *p;
}

template<class T>
T at(const [T; dyn]^ s, size_t i) safe {
  return s[i];
}

#else

// Safety is off here: 'unsafe' and 'choice' are ordinary names.
int unsafe = 0;
int choice(int x) { return x; }

#ifndef CODEGEN
// expected-error@21 {{dereferencing a pointer is unsafe in a safe context}}
// expected-note@21 {{wrap the statement in an 'unsafe' block}}
int use(int* p) {
  return deref(p); // expected-note {{in instantiation of function template specialization 'deref<int>' requested here}}
}
#endif

// CHECK-LABEL: define {{.*}} @_Z2atIiET_U6borrowKu15__safecxx_sliceIS0_Em(
// CHECK: slice.inbounds
auto use_at = &at<int>;

#endif
