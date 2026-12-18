// C migration fixture, stage 1: the C program after the mechanical fixes
// that make it valid C++, and nothing else: one renamed identifier, three
// casts from void*, one cast to an enumeration. It is still valid C, gives
// the same output in both languages, has no -Wc++-compat warnings left, and
// differs from the original in exactly the nine lines the warnings named.
// The fixes are applied by hand today; a stage-1 tool has to reproduce this
// file from Inputs/intbuf.c.
// REQUIRES: safecxx
// RUN: %safecxx -x c++ -std=c++20 %S/Inputs/intbuf-stage1.cpp -o %t
// RUN: %t | FileCheck %s --check-prefix=OUT
// RUN: %safecxx -x c -std=c17 -Wc++-compat -Werror %S/Inputs/intbuf-stage1.cpp -o %t.c
// RUN: %t.c | FileCheck %s --check-prefix=OUT
// RUN: not diff -u %S/Inputs/intbuf.c %S/Inputs/intbuf-stage1.cpp > %t.diff
// RUN: grep -c "^+[^+]" %t.diff | FileCheck %s --check-prefix=CHANGED
// RUN: grep -c "^-[^-]" %t.diff | FileCheck %s --check-prefix=CHANGED

// OUT: sum 29
// OUT-NEXT: max 9
// OUT-NEXT: range 1 9
// OUT-NEXT: even 1
// OUT-NEXT: sorted 9 7 5 4 3 1

// CHANGED: {{^9$}}
