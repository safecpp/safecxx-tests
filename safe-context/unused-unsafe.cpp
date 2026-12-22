// An unsafe-block, unsafe condition or unsafe mem-initializer in a safe
// function that holds no unsafe operation gets a warning, as Rust's
// 'unused_unsafe'. A block that declares nothing gets a fix-it removing the
// keyword; without it, the braces open a scope, so a block that declares
// something keeps it. A block nested in another counts as part of it.
// Template instantiations are not checked: another may need the block.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --implicit-check-not=fix-it:
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-unused-unsafe -Werror %s

#feature on safety

int legacy(int x);
int global = 0;

int read(int* p) safe {
  int x = 0;
  unsafe { x = *p; }       // used: a dereference
  unsafe { x = x + 1; }    // expected-warning {{unnecessary 'unsafe' block: it contains no unsafe operation}}
  unsafe { }               // expected-warning {{unnecessary 'unsafe' block}}
  unsafe { int y = x; x = y; } // expected-warning {{unnecessary 'unsafe' block}}
  unsafe { x = legacy(x); }    // used: a call to a function that is not safe
  unsafe { x = global; }       // used: names a mutable global
  unsafe {                     // used through the nested block
    unsafe { x = *p; }
  }
  if (x > 0)
    unsafe { x = 2; }          // expected-warning {{unnecessary 'unsafe' block}}
  return x;
}

int conditions(int* p) safe {
  if (unsafe *p)               // used
    return 1;
  if (unsafe p == nullptr)     // expected-warning {{unnecessary 'unsafe' condition: it contains no unsafe operation}}
    return 2;
  while (unsafe *p > 3)        // used
    return 3;
  return 0;
}

// Taking the address of an object without a value is allowed only in an
// unsafe-block, where it counts as initializing the object.
void init(int* out) safe;

int initialize() safe {
  int x;
  unsafe { init(&x); }         // used: initializes 'x'
  return x;
}

struct S {
  int* p;
  int a;
  int b;
  S(int* q) safe : p(q), unsafe a(*q), unsafe b(3) {} // expected-warning {{unnecessary 'unsafe' mem-initializer: it contains no unsafe operation}}
};

template<class T>
int deref(T t) safe {
  int x = 0;
  unsafe { x = *t; }           // needed for a pointer, not for an iterator class
  return x;
}

struct counter {
  int n;
  int operator*() const safe { return n; }
};

int use_templates(int* p) safe {
  return deref(p) + deref(counter{1});
}

// A macro may need its block where it is used elsewhere.
#define READ(x, e) unsafe { x = e; }

int in_macro(int y) safe {
  int x = 0;
  READ(x, y)
  return x;
}

// CHECK: fix-it:"{{.*}}":{20:3-20:10}:""
// CHECK: fix-it:"{{.*}}":{21:3-21:10}:""
// CHECK: fix-it:"{{.*}}":{29:5-29:12}:""
