// C migration fixture, stage 0: the original C program. It builds and runs
// as C; Clang's -Wc++-compat names each construct that stage 1 has to fix;
// and compiled as C++ unchanged it is rejected at those same places.
// REQUIRES: safecxx
// RUN: %safecxx -x c -std=c17 %S/Inputs/intbuf.c -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: %safecxx -x c -std=c17 -fsyntax-only -Wc++-compat %S/Inputs/intbuf.c 2>&1 | FileCheck %s --check-prefix=COMPAT
// RUN: not %safecxx -x c++ -std=c++20 -fsyntax-only %S/Inputs/intbuf.c 2>&1 | FileCheck %s --check-prefix=CXX

// OUT: sum 29
// OUT-NEXT: max 9
// OUT-NEXT: range 1 9
// OUT-NEXT: even 1
// OUT-NEXT: sorted 9 7 5 4 3 1

// The three kinds of fix this program needs, with where:
//   a C++ keyword used as a name;
//   a void* converted to another pointer type without a cast;
//   an int converted to an enumeration without a cast.
// COMPAT: intbuf.c:19:{{.*}}identifier 'new' conflicts with a C++ keyword
// COMPAT: intbuf.c:19:{{.*}}implicit conversion when initializing 'struct intbuf *' with an expression of type 'void *' is not permitted in C++
// COMPAT: intbuf.c:39:{{.*}}implicit conversion when initializing 'int *' with an expression of type 'void *' is not permitted in C++
// COMPAT: intbuf.c:101:{{.*}}implicit conversion when initializing 'int *' with an expression of type 'void *' is not permitted in C++
// COMPAT: intbuf.c:128:{{.*}}implicit conversion from 'int' to enumeration type 'enum order' is invalid in C++
// COMPAT: 10 warnings generated

// CXX: intbuf.c:19:{{.*}}error:
// CXX: intbuf.c:39:{{.*}}error: cannot initialize a variable of type 'int *' with an rvalue of type 'void *'
// CXX: intbuf.c:101:{{.*}}error: cannot initialize a variable of type 'int *' with an lvalue of type 'void *'
// CXX: intbuf.c:128:{{.*}}error: cannot initialize a variable of type 'enum order' with an rvalue of type 'int'
