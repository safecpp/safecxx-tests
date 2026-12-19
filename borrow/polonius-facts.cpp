// -fsafecxx-polonius-facts=<dir> writes, for each function that is
// borrow-checked, a directory of Polonius input facts and this checker's
// verdict. Here: one loan, one conflict found by the checker.
// REQUIRES: safecxx
// RUN: rm -rf %t
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -fsafecxx-polonius-facts=%t %s 2>&1 | FileCheck %s --check-prefix=DIAG
// RUN: cat %t/*-conflict/function.txt | FileCheck %s --check-prefix=FN
// RUN: wc -l < %t/0-conflict/loan_issued_at.facts | FileCheck %s --check-prefix=ONE
// RUN: wc -l < %t/0-conflict/fork_loan_errors.facts | FileCheck %s --check-prefix=ONE
// RUN: cat %t/0-conflict/universal_region.facts | FileCheck %s --check-prefix=STATIC

#feature on safety

int conflict() safe {
  int x = 1;
  const int^ r = ^const x;
  x = 2; // DIAG: error: cannot write to 'x' while it is borrowed
  return *r;
}

// FN: conflict{{[[:space:]]}}polonius-facts.cpp:14:5
// ONE: 1
// Only the signature's lifetimes are universal: here, /static.
// STATIC: {{^[0-9]+$}}
