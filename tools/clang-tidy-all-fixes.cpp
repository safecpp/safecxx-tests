// Every Safe C++ fix that clang-tidy can apply, run as the migration pipeline
// in MIGRATION_FIXES.md: param-to-borrow until nothing changes, mark-safe,
// then the compiler's fix-its until nothing changes. Each pass uses
// '-fix-errors' (the input has errors) and '-fix-notes' (several fixes are on
// notes). Some fixes only appear on a later pass: a call is visible to
// param-to-borrow once the compiler's 'mut' makes it resolve, and the borrow
// checker's fixes (initializers, outlives constraints) need a file whose other
// errors are fixed.
// REQUIRES: safecxx, clang-tidy
// RUN: rm -rf %t && mkdir -p %t
// RUN: cp %s %t/input.cpp
// RUN: not %safecxx -std=c++20 -fsyntax-only %t/input.cpp
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// RUN: %clang_tidy -checks='-*,safecxx-mark-safe' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// RUN: %clang_tidy -checks='-*,safecxx-param-to-borrow' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=NOCONFLICT --allow-empty
// The pipeline has reached a fixed point: one more pass with every check
// applies nothing.
// RUN: %clang_tidy -checks='-*,safecxx-*' -fix-errors -fix-notes %t/input.cpp -- -std=c++20 2>&1 | FileCheck %s --check-prefix=STABLE --allow-empty
// The check lines below are comments in the fixed file too; they are removed
// so that a pattern can't match its own comment.
// RUN: sed '/^ *\/\/ /d' %t/input.cpp > %t/fixed.cpp
// RUN: FileCheck %s --check-prefix=FIXED --input-file=%t/fixed.cpp
// What is left needs a fix-it the compiler doesn't have yet: 'unsafe' before
// a mem-initializer.
// RUN: not %safecxx -std=c++20 -fsyntax-only %t/fixed.cpp 2>&1 | FileCheck %s --check-prefix=LEFT

// NOCONFLICT-NOT: conflict
// STABLE-NOT: applied
// LEFT: fixed.cpp:[[#]]:30: error: using a legacy reference is unsafe in a safe context
// LEFT-NOT: error:
// LEFT: 1 error generated.

#feature on safety

struct Counter {
  int n = 0;
  // FIXED: {{^}}  void bump() safe { ++n; }
  void bump() { ++n; }
  // FIXED: {{^}}  int& at() safe { return n; }
  int& at() { return n; }
  // FIXED: {{^}}  const int& at() const safe { return n; }
  const int& at() const { return n; }
};

struct Big {
  int v = 0;
  Big() = default;
  // FIXED: {{^}}  Big(const Big& o) safe : v(o.v) {}
  Big(const Big& o) : v(o.v) {}
};

choice Shape { none, circle(int) };

void take_shared(const int^ p) safe { (void)*p; }
void take_mut(int^ p) safe { *p = 1; }

// Compiler, error fix-it: 'mut' on a call to a non-const member function.
// FIXED: {{^}}void call_bump(Counter c) safe {
// FIXED-NEXT: {{^}}  mut c.bump();
void call_bump(Counter c) {
  c.bump();
}

// Compiler, error fix-it: 'mut' on an lvalue bound to a mutable reference.
// Then, after mark-safe, compiler note: the legacy reference's use wrapped in
// an 'unsafe' block.
// FIXED: {{^}}void bind_ref(int x) safe {
// FIXED-NEXT: {{^}}  int& r = mut x;
// FIXED-NEXT: {{^}}  unsafe { r = 2; }
void bind_ref(int x) {
  int& r = x;
  r = 2;
}

// param-to-borrow (the parameter becomes a borrow, its use '*b') and, in the
// same pass, the compiler's 'cpy' on the implicit copy: the keyword goes
// outside the dereference.
// FIXED: {{^}}Big copy_big(const Big^ b) safe {
// FIXED-NEXT: {{^}}  Big c = cpy *b;
Big copy_big(const Big& b) {
  Big c = b;
  return c;
}

// Compiler, notes: '&x' passed to a borrow parameter.
// FIXED: {{^}}void address_to_borrow(int x) safe {
// FIXED-NEXT: {{^}}  take_shared(x);
// FIXED-NEXT: {{^}}  take_mut(^x);
void address_to_borrow(int x) {
  take_shared(&x);
  take_mut(&x);
}

// Compiler, error fix-it: a choice alternative named without a call.
// FIXED: {{^}}  Shape s = Shape::none();
Shape make_none() {
  Shape s = Shape::none;
  return s;
}

// Compiler, note: the const overload was chosen because the object isn't in
// the mutable context.
// FIXED: {{^}}  unsafe { mut c.at() = 3; }
void const_overload(Counter c) {
  c.at() = 3;
}

// Compiler, note: return-type lifetime elision fails with two borrow
// parameters.
// FIXED: {{^}}auto pick/(a)(const int^/a a, const int^/a b, bool first) safe -> const int^/a {
const int^ pick(const int^ a, const int^ b, bool first) safe {
  return first ? a : b;
}

// Compiler, note: a class member borrow without a named lifetime.
// FIXED: {{^}}struct View/(a) {
// FIXED-NEXT: {{^}}  const int^/a p;
struct View {
  const int^ p;
};

// Compiler, note: an unsafe operation in a safe function.
// FIXED: {{^}}  unsafe { return p[1]; }
int read_second(const int* p) safe {
  return p[1];
}

// Borrow checker, note: a read of a potentially uninitialized local.
// FIXED: {{^}}  int n = 0;
int uninit_read(bool b) safe {
  int n;
  if (b) n = 1;
  return n;
}

// Borrow checker, note: a missing outlives constraint.
// FIXED: {{^}}auto second/(a, b where b : a)(const int^/a x, const int^/b y) safe -> const int^/a {
auto second/(a, b)(const int^/a x, const int^/b y) safe -> const int^/a {
  (void)x;
  return y;
}

// Call sites. A written 'T&' parameter: its call doesn't resolve until the
// compiler's 'mut' is applied (a note), and then param-to-borrow rewrites the
// parameter to 'T^' and 'mut x' to '^x'. A pointer used only through '*' and
// a 'const T&' become shared borrows; '&x' at the call loses its '&'.
// FIXED: {{^}}static void setv(int^ v) safe { *v = 1; }
static void setv(int& v) { v = 1; }
// FIXED: {{^}}static void bump_all(Counter^ c) safe { c.bump(); }
static void bump_all(Counter& c) { c.bump(); }
// FIXED: {{^}}static int first(const int^ p) safe { return *p; }
static int first(const int* p) { return *p; }
// FIXED: {{^}}static int sum(const int^ a, int b) safe { return *a + b; }
static int sum(const int& a, int b) { return a + b; }

// A pointer whose object is changed by a call that needs 'mut': until the
// compiler's 'mut' is applied the call is an error, which hides the write, so
// param-to-borrow waits for the next pass and then gives a mutable borrow.
// mark-safe leaves virtual functions alone, so the calls to them and the
// declaration (its destructor) end up in 'unsafe' blocks, which open no scope.
struct Walker {
  virtual ~Walker();
  virtual void step();
};
// FIXED: {{^}}static void walk(Walker^ w) safe {
// FIXED-NEXT: {{^}}  unsafe { mut w->step(); }
static void walk(Walker* w) {
  w->step();
}
// FIXED: {{^}}void walk_local() safe {
// FIXED-NEXT: {{^}}  unsafe { Walker w; }
// FIXED-NEXT: {{^}}  walk(^w);
void walk_local() {
  Walker w;
  walk(&w);
}

// FIXED: {{^}}int caller() safe {
// FIXED: {{^}}  setv(^x);
// FIXED-NEXT: {{^}}  bump_all(^c);
// FIXED-NEXT: {{^}}  return first(x) + sum(x, 1);
int caller() {
  int x = 0;
  Counter c;
  setv(x);
  bump_all(c);
  return first(&x) + sum(x, 1);
}
