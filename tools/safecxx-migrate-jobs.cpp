// safecxx_migrate.py with -j runs clang-tidy processes side by side, none of
// which changes a file, and applies their fixes together: a fix in a header
// that two files include is applied once. The result is what the run without
// -j gives, where the files are done in turn. In both, a pass leaves out the
// files that nothing has changed for since the check last ran on them.
// REQUIRES: safecxx, clang-tidy, pyyaml
// RUN: rm -rf %t && mkdir -p %t/turn %t/jobs
// RUN: cp %S/Inputs/migrate-shared/* %t/turn
// RUN: cp %S/Inputs/migrate-shared/* %t/jobs
// RUN: %migrate_tool --clang-tidy %clang_tidy --allow-dirty --root %t/turn %t/turn/a.cpp %t/turn/b.cpp -- -std=c++20 > %t/turn.txt
// RUN: %migrate_tool --clang-tidy %clang_tidy --allow-dirty -j 2 --root %t/jobs %t/jobs/a.cpp %t/jobs/b.cpp -- -std=c++20 > %t/jobs.txt
// RUN: diff -r %t/turn %t/jobs
// RUN: FileCheck %s --check-prefix=TURN < %t/turn.txt
// RUN: FileCheck %s --check-prefix=JOBS < %t/jobs.txt
// RUN: FileCheck %s --check-prefix=HEADER < %t/jobs/shared.h
// RUN: %safecxx -std=c++20 -fsyntax-only %t/jobs/b.cpp

// In turn, b.cpp sees the header as a.cpp left it. The second pass runs one
// file only: the first changed nothing that the other is compiled from.
// TURN: 1. parameters to borrows, pass 1: {{[1-9][0-9]*}} fixes applied (2 files run)
// TURN: 1. parameters to borrows, pass 2: 0 fixes applied (1 files run)
// TURN: 2. mark functions safe: {{[1-9][0-9]*}} fixes applied (2 files run)

// JOBS: 1. parameters to borrows, pass 1: {{[1-9][0-9]*}} fixes applied (2 files run)
// JOBS: 2. mark functions safe: {{[1-9][0-9]*}} fixes applied (2 files run)

// What no fix covers is counted: 'p[i]' in a.cpp, an argument in a loop body
// without braces.
// TURN: left for a person: 1 errors in 1 files
// TURN-NEXT: 1 pointer arithmetic is unsafe in a safe context
// TURN: 1 a.cpp
// JOBS: left for a person: 1 errors in 1 files
// JOBS-NEXT: 1 pointer arithmetic is unsafe in a safe context
// JOBS: 1 a.cpp

// HEADER: void add(const int^ x) safe { sum += *x; }
// HEADER: inline int twice(const int^ x) safe { return *x + *x; }
