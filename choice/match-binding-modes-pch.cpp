// Binding modes survive a precompiled header: the mode is read back with
// the pattern, and the binding's holding variable with the binding, so code
// using the header is generated as without it.
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch %s -o %t/modes.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/modes.pch \
// RUN:   -Xclang -ast-print %s | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -S -emit-llvm -fno-discard-value-names -o - -Xclang -include-pch -Xclang %t/modes.pch %s \
// RUN:   | FileCheck %s --check-prefix=IR

#ifndef HEADER
#define HEADER
#feature on safety

choice C {
  default a,
  b(int),
};

inline int read(C c) {
  return match(c) {
    .b(^const x) if *x > 0 => *x;
    .b(cpy y) => y;
    _ => 0;
  };
}

template<class T> int generic(T t) {
  return match(t) { .b(^const x) => *x; _ => 0; };
}

#else
#feature on safety

int use(C c) { return read(cpy c) + generic(cpy c); }

#endif

// PRINT: .b(^const x) if *x > 0 => *x;
// PRINT: .b(cpy y) => y;
// PRINT: .b(^const x) => *x;

// IR-LABEL: define linkonce_odr {{.*}}i32 @_Z4read1C(
// IR: %x = alloca ptr
// IR: %y = alloca i32
// IR: store ptr %{{.*}}, ptr %x
// IR: %match = load i32, ptr %match.slot
// IR-LABEL: define linkonce_odr {{.*}}i32 @_Z7genericI1CEiT_(
// IR: %x = alloca ptr
