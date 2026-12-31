// safecxx_migrate.py runs the migration stages of MIGRATION_FIXES.md to a
// fixed point: parameters to borrows, 'safe' on every function, then the
// compiler's fix-its. With --add-feature it starts from plain C++. A file
// that has no '#feature on safety' is left as it is, and what no fix covers
// is listed at the end.
// REQUIRES: safecxx, safecxx-scripts, clang-tidy
// RUN: rm -rf %t && mkdir -p %t
// RUN: cp %s %t/input.cpp
// RUN: cp %S/Inputs/migrate-plain.cpp %t/plain.cpp
//
// Without --add-feature nothing is changed.
// RUN: %migrate_tool --clang-tidy %clang_tidy --allow-dirty --root %t %t/plain.cpp -- -std=c++20 > %t/plain.txt
// RUN: FileCheck %s --check-prefix=PLAIN < %t/plain.txt
// RUN: diff %S/Inputs/migrate-plain.cpp %t/plain.cpp
//
// RUN: %migrate_tool --clang-tidy %clang_tidy --allow-dirty --add-feature --root %t --json %t/out.json %t/input.cpp -- -std=c++20 > %t/out.txt
// RUN: FileCheck %s < %t/out.txt
// RUN: FileCheck %s --check-prefix=JSON < %t/out.json
// The check lines below are comments in the fixed file too; they are removed
// so that a pattern can't match its own comment.
// RUN: sed '/^ *\/\/ /d' %t/input.cpp > %t/fixed.cpp
// RUN: FileCheck %s --check-prefix=FIXED --input-file=%t/fixed.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only %t/fixed.cpp
//
// A second run finds nothing to do.
// RUN: %migrate_tool --clang-tidy %clang_tidy --allow-dirty --root %t %t/input.cpp -- -std=c++20 > %t/again.txt
// RUN: FileCheck %s --check-prefix=AGAIN < %t/again.txt
//
// No files, and no compilation database.
// RUN: not %migrate_tool --clang-tidy %clang_tidy -p %t 2>&1 | FileCheck %s --check-prefix=NODB

// PLAIN: Safe C++ migration of 1 files under
// PLAIN: 1 files have no '#feature on safety' and aren't changed; --add-feature adds it
// PLAIN: 0 fixes applied in all
// PLAIN: every file compiles

// CHECK: Safe C++ migration of 1 files under
// CHECK: '#feature on safety' added to 1 files
// CHECK: 1. parameters to borrows, pass 1: {{[1-9][0-9]*}} fixes applied
// CHECK: 1. parameters to borrows, pass {{[0-9]+}}: 0 fixes applied
// CHECK: 2. mark functions safe: {{[1-9][0-9]*}} fixes applied
// CHECK: 3. compiler fix-its, pass 1: {{[1-9][0-9]*}} fixes applied
// CHECK: 3. compiler fix-its, pass {{[0-9]+}}: 0 fixes applied
// CHECK: {{[1-9][0-9]*}} fixes applied in all
// CHECK: every file compiles
// CHECK: Read the diff before committing.

// JSON: "files": 1,
// JSON: "feature_added": 1,
// JSON: "files_without_feature": 0,
// JSON: "errors_left": 0,

// AGAIN: 1. parameters to borrows, pass 1: 0 fixes applied
// AGAIN: 2. mark functions safe: 0 fixes applied
// AGAIN: 3. compiler fix-its, pass 1: 0 fixes applied
// AGAIN: 0 fixes applied in all
// AGAIN: every file compiles

// NODB: safecxx_migrate: {{.*}}compile_commands.json{{.*}}; pass -p with the directory of compile_commands.json, or give the compiler flags after '--'

#include <cstddef>

// The directive goes after the last #include.
// FIXED: #include <cstddef>
// FIXED-EMPTY:
// FIXED-NEXT: #feature on safety

struct Counter {
  int n = 0;
  // FIXED: {{^}}  void bump() safe { ++n; }
  void bump() { ++n; }
  // FIXED: {{^}}  int get() const safe { return n; }
  int get() const { return n; }
};

// A reference parameter becomes a borrow.
// FIXED: {{^}}int read(const int^ x) safe { return *x; }
int read(const int& x) { return x; }

// A pointer that is only dereferenced becomes one too when every call is in
// the file, and the calls follow.
// FIXED: {{^}}static int deref(const int^ p) safe { return *p; }
static int deref(const int* p) { return *p; }

// Pointer arithmetic stays, in an unsafe block for a person to review.
// FIXED: {{^}}int element(const int* p, std::size_t i) safe { unsafe { return p[i]; } }
int element(const int* p, std::size_t i) { return p[i]; }

// FIXED: {{^}}int use() safe {
int use() {
  Counter c;
  // FIXED: {{^}}  mut c.bump();
  c.bump();
  int v = 1;
  // FIXED: {{^}}  return read(v) + deref(v) + c.get();
  return read(v) + deref(&v) + c.get();
}
