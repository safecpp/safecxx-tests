// safecxx_unsafe_audit.py lists the unsafe regions the compiler's report
// names: blocks, conditions, mem-initializers and match arms, each with the
// function it is in and the 'SAFETY:' comment on the lines immediately above
// it. A region inside an unsafe block is part of the block. A comment that
// doesn't start 'SAFETY:', or one with a blank line after it, is not a
// reason. Each region also says what it holds that needs the 'unsafe': raw
// pointers, legacy references, calls of functions that aren't safe (of the
// project, which is the code under --root, or from outside it), or nothing.
// A region in a template isn't searched.
// REQUIRES: safecxx, safecxx-scripts
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-unused-unsafe -Xclang -fsafecxx-port-report=%t.json %s
// RUN: FileCheck %s --check-prefix=REPORT < %t.json
// RUN: %audit_tool --reports %t.json --root %S --json %t.out.json --markdown %t.md > %t.txt
// RUN: FileCheck %s < %t.txt
// RUN: FileCheck %s --check-prefix=JSON < %t.out.json
// RUN: FileCheck %s --check-prefix=MD < %t.md
// RUN: %audit_tool --reports %t.json --root %S --missing > %t.missing.txt
// RUN: FileCheck %s --check-prefix=MISSING < %t.missing.txt
// RUN: not %audit_tool --reports %t.json --root %S --summary > %t.summary.txt --fail-undocumented 2> %t.err
// RUN: FileCheck %s --check-prefix=UNDER < %t.err
// RUN: FileCheck %s --check-prefix=SUMMARY < %t.summary.txt

#feature on safety

choice Shape { none, circle(int) };

int read(const int* p) safe {
  // SAFETY: the caller passes a pointer to a live int.
  unsafe { return *p; }
}

int sum(const int* p, int n) safe {
  int total = 0;
  // Not a reason: it doesn't start with the word.
  unsafe { total = *p; }

  // SAFETY: p has n elements,
  // and i stays below n.
  for (int i = 1; unsafe i < *p; ++i) {
    /* SAFETY: i < n was checked by the loop. */
    unsafe {
      total += p[i];
      unsafe { total += 0; }
    }
  }
  // SAFETY: this comment has a blank line after it.

  if (unsafe *p > n)
    total = 0;
  return total;
}

struct Holder {
  int value;
  Holder(const int* p) safe
      // SAFETY: p is never null here.
      : unsafe value(*p) {}
};

int area(Shape s, const int* scale) safe {
  return match (s) {
    .none => 0;
    // SAFETY: scale points to the caller's int.
    .circle(r) => unsafe r * *scale;
  };
}

int legacy(int x);
int twice(const int& x);

int calls(unsigned u, int v) safe {
  unsafe { v = legacy(v) + legacy(1); }
  unsafe { v += __builtin_clz(u); }
  unsafe { v += twice(v); }
  unsafe { v += 1; }
  return v;
}

template<class T>
T generic(const T* p) safe {
  unsafe { return *p; }
}

// REPORT: "name": "read"
// REPORT: "unsafe_regions": [
// REPORT-NEXT: {
// REPORT-NEXT: "kind": "block",
// REPORT-NEXT: "location": "{{.*}}safecxx-unsafe-audit.cpp:29:3",
// REPORT-NEXT: "lines": 1,
// REPORT-NEXT: "operations": [
// REPORT-NEXT: {
// REPORT-NEXT: "kind": "pointer dereference",
// REPORT-NEXT: "location": "{{.*}}safecxx-unsafe-audit.cpp:29:19"
// REPORT-NEXT: }
// REPORT-NEXT: ]
// A builtin has no declaration, so no place of its own.
// REPORT: "callee": "legacy",
// REPORT-NEXT: "callee_location": "{{.*}}safecxx-unsafe-audit.cpp:68:5"
// REPORT: "callee": "__builtin_clz"
// REPORT-NEXT: }
// A region in a template has no list of operations.
// REPORT: "name": "generic"
// REPORT: "kind": "block",
// REPORT-NEXT: "location": "{{.*}}safecxx-unsafe-audit.cpp:81:3",
// REPORT-NEXT: "lines": 1
// REPORT-NEXT: }

// CHECK: Unsafe regions under
// CHECK: safecxx-unsafe-audit.cpp
// CHECK-NEXT: 29 block, in read
// CHECK-NEXT: unsafe { return *p; }
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: SAFETY: the caller passes a pointer to a live int.
// CHECK-NEXT: 35 block, in sum
// CHECK-NEXT: unsafe { total = *p; }
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 39 condition, in sum
// CHECK-NEXT: for (int i = 1; unsafe i < *p; ++i) {
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: SAFETY: p has n elements, and i stays below n.
// CHECK-NEXT: 41 block, 4 lines, in sum
// CHECK-NEXT: unsafe {
// CHECK-NEXT: holds: pointer arithmetic
// CHECK-NEXT: SAFETY: i < n was checked by the loop.
// CHECK-NEXT: 48 condition, in sum
// CHECK-NEXT: if (unsafe *p > n)
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 57 mem-initializer, in Holder::Holder
// CHECK-NEXT: : unsafe value(*p) {}
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: SAFETY: p is never null here.
// CHECK-NEXT: 64 match arm, in area
// CHECK-NEXT: .circle(r) => unsafe r * *scale;
// CHECK-NEXT: holds: pointer dereference
// CHECK-NEXT: SAFETY: scale points to the caller's int.
// CHECK-NEXT: 72 block, in calls
// CHECK-NEXT: unsafe { v = legacy(v) + legacy(1); }
// CHECK-NEXT: holds: call to legacy
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 73 block, in calls
// CHECK-NEXT: unsafe { v += __builtin_clz(u); }
// CHECK-NEXT: holds: call to __builtin_clz
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 74 block, in calls
// CHECK-NEXT: unsafe { v += twice(v); }
// CHECK-NEXT: holds: call to twice
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 75 block, in calls
// CHECK-NEXT: unsafe { v += 1; }
// CHECK-NEXT: holds nothing that needs it
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 81 block, in generic
// CHECK-NEXT: unsafe { return *p; }
// CHECK-NEXT: in a template, so what it holds wasn't looked for
// CHECK-NEXT: no SAFETY comment
// CHECK-EMPTY:
// CHECK-NEXT: unsafe regions 12 (15 lines)
// CHECK-NEXT: block 8
// CHECK-NEXT: condition 2
// CHECK-NEXT: mem-initializer 1
// CHECK-NEXT: match arm 1
// CHECK-NEXT: with a SAFETY comment 5 41.7%
// CHECK-NEXT: without one 7
// CHECK-EMPTY:
// CHECK-NEXT: what the regions are needed for regions only that
// CHECK-NEXT: raw pointer 7 7
// CHECK-NEXT: call into the project 2 2
// CHECK-NEXT: call outside the project 1 1
// CHECK-NEXT: nothing: the unsafe can go 1
// CHECK-NEXT: not looked for (in a template) 1
// CHECK-EMPTY:
// CHECK-NEXT: functions of the project that aren't safe, by the regions that call them
// CHECK-NEXT: 1 legacy
// CHECK-NEXT: 1 twice
// CHECK-EMPTY:
// CHECK-NEXT: functions outside the project, by the regions that call them
// CHECK-NEXT: 1 __builtin_clz
// CHECK: files with the most regions without a SAFETY comment
// CHECK-NEXT: 7 safecxx-unsafe-audit.cpp

// JSON: "regions": 12,
// JSON: "documented": 5,
// JSON: "undocumented": 7,
// JSON: "unneeded": 1,
// JSON: "not_searched": 1,
// JSON: "kind": "mem-initializer",
// JSON: "function": "Holder::Holder",
// JSON: "reason": "p is never null here.",

// MD: 12 regions, 5 with a `SAFETY:` comment and 7 without.
// MD: - [ ] line 29, block in `read`: the caller passes a pointer to a live int.
// MD: - [ ] line 35, block in `sum`: **no SAFETY comment**

// MISSING-NOT: 29 block
// MISSING: 35 block, in sum
// MISSING-NOT: 39 condition
// MISSING: 48 condition, in sum
// MISSING: unsafe regions 12

// SUMMARY-NOT: block, in
// SUMMARY: unsafe regions 12
// SUMMARY: raw pointer 7 7
// UNDER: safecxx_unsafe_audit: 7 unsafe regions have no SAFETY comment
