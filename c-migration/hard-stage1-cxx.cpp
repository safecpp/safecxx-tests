// Hard C migration fixture, stage 1: Inputs/symtab.c after the mechanical
// fixes that make it valid C++, and nothing else: nine casts from void*, and
// the forward declaration of the const table made `extern` with its
// definition no longer `static`. It is still valid C, gives the same output
// in both languages, has no -Wc++-compat warnings left, and differs from
// the original in exactly eleven lines.
//
// Three C constructs remain that C++ has only as Clang extensions, which
// -pedantic names: the flexible array member, the array designators of the
// table, and the variable-length array. Stage 1 leaves them; stage 2 removes
// them.
// REQUIRES: safecxx
// RUN: %safecxx -x c++ -std=c++20 -Wno-c99-designator -Wno-vla-cxx-extension %S/Inputs/symtab-stage1.cpp -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: %safecxx -x c -std=c17 -Wc++-compat -Werror %S/Inputs/symtab-stage1.cpp -o %t.c
// RUN: %t.c | FileCheck %s --check-prefix=OUT
// RUN: %safecxx -x c -std=c17 %S/Inputs/symtab.c -o %t.orig
// RUN: %t.orig > %t.orig.out
// RUN: %t > %t.cxx.out
// RUN: diff -u %t.orig.out %t.cxx.out
// RUN: not diff -u %S/Inputs/symtab.c %S/Inputs/symtab-stage1.cpp > %t.diff
// RUN: grep -c "^+[^+]" %t.diff | FileCheck %s --check-prefix=CHANGED
// RUN: grep -c "^-[^-]" %t.diff | FileCheck %s --check-prefix=CHANGED
// RUN: %safecxx -x c++ -std=c++20 -pedantic -fsyntax-only %S/Inputs/symtab-stage1.cpp 2>&1 | FileCheck %s --check-prefix=EXT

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

// CHANGED: {{^11$}}

// EXT: symtab-stage1.cpp:87:{{.*}}warning: flexible array members are a C99 feature
// EXT: symtab-stage1.cpp:180:{{.*}}warning: array designators are a C99 extension
// EXT: symtab-stage1.cpp:415:{{.*}}warning: variable length arrays in C++ are a Clang extension
// EXT: 3 warnings generated
