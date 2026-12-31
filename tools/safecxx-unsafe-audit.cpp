// safecxx_unsafe_audit.py lists the unsafe regions the compiler's report
// names: blocks, conditions, mem-initializers and match arms, each with the
// function it is in and the 'SAFETY:' comment on the lines immediately above
// it. A region inside an unsafe block is part of the block. A comment that
// doesn't start 'SAFETY:', or one with a blank line after it, is not a
// reason.
// REQUIRES: safecxx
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

// REPORT: "name": "read"
// REPORT: "unsafe_regions": [
// REPORT-NEXT: {
// REPORT-NEXT: "kind": "block",
// REPORT-NEXT: "location": "{{.*}}safecxx-unsafe-audit.cpp:26:3",
// REPORT-NEXT: "lines": 1

// CHECK: Unsafe regions under
// CHECK: safecxx-unsafe-audit.cpp
// CHECK-NEXT: 26  block, in read
// CHECK-NEXT: unsafe { return *p; }
// CHECK-NEXT: SAFETY: the caller passes a pointer to a live int.
// CHECK-NEXT: 32  block, in sum
// CHECK-NEXT: unsafe { total = *p; }
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 36  condition, in sum
// CHECK-NEXT: for (int i = 1; unsafe i < *p; ++i) {
// CHECK-NEXT: SAFETY: p has n elements, and i stays below n.
// CHECK-NEXT: 38  block, 4 lines, in sum
// CHECK-NEXT: unsafe {
// CHECK-NEXT: SAFETY: i < n was checked by the loop.
// CHECK-NEXT: 45  condition, in sum
// CHECK-NEXT: if (unsafe *p > n)
// CHECK-NEXT: no SAFETY comment
// CHECK-NEXT: 54  mem-initializer, in Holder::Holder
// CHECK-NEXT: : unsafe value(*p) {}
// CHECK-NEXT: SAFETY: p is never null here.
// CHECK-NEXT: 61  match arm, in area
// CHECK-NEXT: .circle(r) => unsafe r * *scale;
// CHECK-NEXT: SAFETY: scale points to the caller's int.
// CHECK-EMPTY:
// CHECK-NEXT: unsafe regions 7 (10 lines)
// CHECK-NEXT: block 3
// CHECK-NEXT: condition 2
// CHECK-NEXT: mem-initializer 1
// CHECK-NEXT: match arm 1
// CHECK-NEXT: with a SAFETY comment 5 71.4%
// CHECK-NEXT: without one 2
// CHECK: files with the most regions without a SAFETY comment
// CHECK-NEXT: 2 safecxx-unsafe-audit.cpp

// JSON: "regions": 7,
// JSON: "documented": 5,
// JSON: "undocumented": 2,
// JSON: "kind": "mem-initializer",
// JSON: "function": "Holder::Holder",
// JSON: "reason": "p is never null here.",

// MD: 7 regions, 5 with a `SAFETY:` comment and 2 without.
// MD: - [ ] line 26, block in `read`: the caller passes a pointer to a live int.
// MD: - [ ] line 32, block in `sum`: **no SAFETY comment**

// MISSING-NOT: 26  block
// MISSING: 32  block, in sum
// MISSING-NOT: 36  condition
// MISSING: 45  condition, in sum
// MISSING: unsafe regions 7

// SUMMARY-NOT: block, in
// SUMMARY: unsafe regions 7
// UNDER: safecxx_unsafe_audit: 2 unsafe regions have no SAFETY comment
