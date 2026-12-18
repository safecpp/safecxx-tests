// safecxx-param-to-borrow end to end: a safe function can't use a legacy
// reference, so this file doesn't compile; clang-tidy's fixes give code the
// fork accepts, borrow checker included, with the callers unchanged.
// '-fix-errors' is needed because the input has errors.
// REQUIRES: safecxx, clang-tidy
// RUN: rm -rf %t && mkdir -p %t
// RUN: cp %s %t/input.cpp
// RUN: not %safecxx -std=c++20 -fsyntax-only %t/input.cpp
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=TIDY
// The check lines are comments in the fixed file too; they are removed so
// that a pattern can't match its own comment.
// RUN: sed '/^ *\/\/ /d' %t/input.cpp > %t/fixed.cpp
// RUN: FileCheck %s --check-prefix=FIXED --input-file=%t/fixed.cpp
// RUN: %safecxx -std=c++20 -fsyntax-only %t/input.cpp

#feature on safety

struct Rect { int w; int h; int area(const self^) safe { return self->w * self->h; } };

struct Grid {
  int base;
  int at(const self^, int i) safe { return self->base + i; }
};

// TIDY: warning: parameter 'r' can be the borrow 'const Rect^'
// FIXED: {{^ *}}int area_of(const Rect^ r) safe {
int area_of(const Rect& r) safe {
  return r.area() + r.w;
}

// TIDY: warning: parameter 'g' can be the borrow 'const Grid^'
// FIXED: {{^ *}}int sum(const Grid^ g, int n) safe {
// FIXED: {{^ *}}total = total + g.at(i);
int sum(Grid& g, int n) safe {
  int total = 0;
  for (int i = 0; i < n; ++i)
    total = total + g.at(i);
  return total;
}

// TIDY: warning: parameter 'x' can be the borrow 'const int^'
// FIXED: {{^ *}}int add(const int^ x, int y) safe { return *x + y; }
int add(const int& x, int y) safe { return x + y; }

// TIDY: warning: parameter 'r' is written through
// FIXED: {{^ *}}void widen(Rect& r) { r.w = r.w + 1; }
void widen(Rect& r) { r.w = r.w + 1; }

// With internal linkage all callers are here, so a written reference
// becomes a mutable borrow and each 'mut x' becomes '^x'.
// TIDY: warning: parameter 'r' can be the borrow 'Rect^'
// TIDY: warning: parameter 'count' can be the borrow 'int^'
// FIXED: {{^ *}}static void stretch(Rect^ r, int^ count) safe { r.h = r.h * 2; *count = *count + 1; }
static void stretch(Rect& r, int& count) safe { r.h = r.h * 2; count = count + 1; }

// A pointer that is only dereferenced becomes a borrow; '&x' at each call
// becomes 'x' or '^x'.
// TIDY: warning: parameter 'p' can be the borrow 'const Rect^'
// FIXED: {{^ *}}static int height(const Rect^ p) { return p->h + (*p).h; }
static int height(const Rect* p) { return p->h + (*p).h; }
// TIDY: warning: parameter 'p' can be the borrow 'Rect^'
// FIXED: {{^ *}}static void shrink(Rect^ p) { p->w = p->w - 1; }
static void shrink(Rect* p) { p->w = p->w - 1; }

int callers() safe {
  Rect r { 2, 3 };
  Grid g { 1 };
  int n = 5;
  int counts[2] { 0, 0 };
  // FIXED: {{^ *}}stretch(^r, ^counts[1]);
  stretch(mut r, mut counts[1]);
  return area_of(r) + sum(g, 4) + add(n, 1) + counts[1];
}

int pointer_callers() {
  Rect r { 2, 3 };
  // FIXED: {{^ *}}shrink(^r);
  shrink(&r);
  // FIXED: {{^ *}}return height(r);
  return height(&r);
}
