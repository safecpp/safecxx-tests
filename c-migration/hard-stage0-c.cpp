// Hard C migration fixture, stage 0: the original C program, Inputs/symtab.c.
// It builds and runs as C. Clang's -Wc++-compat names each construct that
// stage 1 has to fix: nine conversions from void* and one tentative
// definition. Compiled as C++ unchanged it is rejected at those places.
// REQUIRES: safecxx
// RUN: %safecxx -x c -std=c17 %S/Inputs/symtab.c -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: %safecxx -x c -std=c17 -fsyntax-only -Wc++-compat %S/Inputs/symtab.c 2>&1 | FileCheck %s --check-prefix=COMPAT
// RUN: %safecxx -x c -std=c17 -fsyntax-only -Wc++-compat %S/Inputs/symtab.c 2>&1 | grep -c "Wimplicit-void-ptr-cast" | FileCheck %s --check-prefix=CASTS
// RUN: %safecxx -x c -std=c17 -fsyntax-only -Wc++-compat %S/Inputs/symtab.c 2>&1 | grep -c "Wtentative-definition-compat" | FileCheck %s --check-prefix=TENTATIVE
// RUN: not %safecxx -x c++ -std=c++20 -fsyntax-only %S/Inputs/symtab.c 2>&1 | FileCheck %s --check-prefix=CXX

// OUT: parsed 5, hook saw 5, error 0
// OUT-NEXT: dims (list, weight 3, after title) = [3,4,5]
// OUT-NEXT: nested (list, weight 5, after dims) = [1,['a','bc'],2.5]
// OUT-NEXT: ratio (real, weight 1, after width) = 2.5
// OUT-NEXT: title (text, weight 11, after ratio) = 'hello world'
// OUT-NEXT: width (int, weight 1, after -) = 42
// OUT-NEXT: dims refs 2
// OUT-NEXT: alias refs 1, after nested
// OUT-NEXT: title without l: heo word
// OUT-NEXT: lookup of an int: -1, error ENOENT
// OUT-NEXT: bad name: -1, error EILSEQ
// OUT-NEXT: bits of 2.5: 4004000000000000
// OUT-NEXT: list of one shared int: weight 2, refs 2
// OUT-NEXT: symbols 5

// The two kinds of fix this program needs, with where:
//   a void* (from malloc, calloc, realloc or memchr) converted to another
//   pointer type without a cast;
//   a const array declared before it is defined, which C calls a tentative
//   definition and C++ a redefinition.
// COMPAT: symtab.c:101:{{.*}}implicit conversion when initializing 'struct value *' with an expression of type 'void *' is not permitted in C++
// COMPAT: symtab.c:133:{{.*}}implicit conversion when assigning to 'struct value **' from type 'void *' is not permitted in C++
// COMPAT: symtab.c:179:{{.*}}duplicate declaration of 'ops' is invalid in C++
// COMPAT: symtab.c:204:{{.*}}implicit conversion when assigning to 'struct symbol *' from type 'void *' is not permitted in C++
// COMPAT: symtab.c:270:{{.*}}implicit conversion when assigning to 'char *' from type 'void *' is not permitted in C++
// COMPAT: symtab.c:292:{{.*}}implicit conversion when initializing 'const char *' with an expression of type 'void *' is not permitted in C++
// COMPAT: symtab.c:299:{{.*}}implicit conversion when assigning to 'char *' from type 'void *' is not permitted in C++
// COMPAT: symtab.c:319:{{.*}}implicit conversion when initializing 'struct value **' with an expression of type 'void *' is not permitted in C++
// COMPAT: symtab.c:375:{{.*}}implicit conversion when initializing 'const char *' with an expression of type 'void *' is not permitted in C++
// COMPAT: symtab.c:454:{{.*}}implicit conversion when assigning to 'char *' from type 'void *' is not permitted in C++
// COMPAT: 10 warnings generated

// CASTS: {{^9$}}
// TENTATIVE: {{^1$}}

// As C++ the tentative definition is two errors: a const array with no
// initializer, and its redefinition.
// CXX: symtab.c:101:{{.*}}error: cannot initialize a variable of type 'struct value *' with an rvalue of type 'void *'
// CXX: symtab.c:133:{{.*}}error: assigning to 'struct value **' from incompatible type 'void *'
// CXX: symtab.c:155:{{.*}}error: default initialization of an object of const type 'const struct kind_ops[4]'
// CXX: symtab.c:179:{{.*}}error: redefinition of 'ops'
// CXX: symtab.c:204:{{.*}}error: assigning to 'struct symbol *' from incompatible type 'void *'
// CXX: symtab.c:270:{{.*}}error: assigning to 'char *' from incompatible type 'void *'
// CXX: symtab.c:292:{{.*}}error: cannot initialize a variable of type 'const char *' with an rvalue of type 'const void *'
// CXX: symtab.c:299:{{.*}}error: assigning to 'char *' from incompatible type 'void *'
// CXX: symtab.c:319:{{.*}}error: cannot initialize a variable of type 'struct value **' with an rvalue of type 'void *'
// CXX: symtab.c:375:{{.*}}error: cannot initialize a variable of type 'const char *' with an rvalue of type 'const void *'
// CXX: symtab.c:454:{{.*}}error: assigning to 'char *' from incompatible type 'void *'
// CXX: 11 errors generated
