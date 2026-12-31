// safecxx_progress.py adds up the compiler's report: the functions that are
// safe, those in code with the feature that aren't, those in code without
// it, and the unsafe blocks. A lambda is part of its function, a nested
// unsafe block part of the outer one, and a declaration isn't counted.
// REQUIRES: safecxx, safecxx-scripts
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-port-report=%t.json %s
// RUN: FileCheck %s --check-prefix=REPORT < %t.json
// RUN: %progress_tool --reports %t.json --root %S --by-dir 0 --json %t.out.json > %t.txt
// RUN: FileCheck %s < %t.txt
// RUN: FileCheck %s --check-prefix=JSON < %t.out.json
// RUN: not %progress_tool --reports %t.json --root %S --fail-under 90 > /dev/null 2> %t.err
// RUN: FileCheck %s --check-prefix=UNDER < %t.err

#include "Inputs/progress-legacy.h"

#feature on safety

int first(const int *p) safe {
  unsafe {
    int x = *p;
    unsafe {
      x += *p;
    }
    return x;
  }
}

int add(int a, int b) safe {
  auto f = [](int x) safe { return x + 1; };
  return f(a) + b;
}

int not_yet(const int *p) {
  return *p;
}

int declared_only(int x) safe;

// REPORT: "name": "first"
// REPORT: "lines": 9,
// REPORT: "unsafe_blocks": 1,
// REPORT: "unsafe_lines": 7,
// REPORT: "name": "not_yet"
// REPORT: "unsafe_blocks": 0,
// REPORT: "unchecked_functions": [
// REPORT: "name": "legacy_twice"
// REPORT: "lines": 3
// REPORT: "name": "legacy_counter::bump"

// CHECK: files with '#feature on safety' 1 of 2
// CHECK: safe 2 40.0% 13 59.1%
// CHECK: feature on, not yet safe 1 20.0% 3 13.6%
// CHECK: feature off 2 40.0% 6 27.3%
// CHECK: all 5 22
// CHECK: unsafe blocks 1 (7 lines)
// CHECK: lines the compiler checks 6 27.3%
// CHECK: safe functions portable to Rust {{[0-9]}} of 2
// CHECK: largest functions not yet safe
// CHECK-NEXT: 3 lines legacy_twice ({{.*}}progress-legacy.h:3, feature off)
// CHECK: measure conversion, not safety

// JSON: "safe": 2,
// JSON: "feature_on_not_safe": 1,
// JSON: "feature_off": 2
// JSON: "safe_function_share": 40.0,

// UNDER: 40.0% of the functions are safe, below the 90.0% asked for
