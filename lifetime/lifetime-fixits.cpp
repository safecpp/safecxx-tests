// Fix-its for missing lifetimes, as Rust suggests them ("consider introducing
// a named lifetime parameter"): one lifetime 'a on the function or class,
// named on every borrow that has none. A leading return type can't name the
// function's lifetimes, so it moves to a trailing return type. The fix-its
// are on notes: clangd offers them, and clang-tidy applies them with
// --fix-notes. Inputs/lifetime-fixits-applied.cpp is this file with them
// applied, and compiles.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s
// RUN: %safecxx -std=c++20 -fsyntax-only %S/Inputs/lifetime-fixits-applied.cpp

#feature on safety

const int^ pick(const int^ x, const int^ y) safe { return x; }
// expected-error@-1 {{cannot infer the lifetime of the return type}}
// expected-note@-2 {{consider introducing a named lifetime parameter 'a'}}
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{15:1-15:11}:"auto"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{15:16-15:16}:"/(a)"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{15:27-15:27}:"/a"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{15:41-15:41}:"/a"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{15:49-15:49}:" -> const int^/a"

auto pick2(const int^ x, int^ y) safe -> const int^ { return x; }
// expected-error@-1 {{cannot infer the lifetime of the return type}}
// expected-note@-2 {{consider introducing a named lifetime parameter 'a'}}
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{24:11-24:11}:"/(a)"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{24:22-24:22}:"/a"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{24:30-24:30}:"/a"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{24:52-24:52}:"/a"

// The class gets its lifetime parameter once, with the first member's fix.
struct Holder {
  const int^ p; // expected-error {{member 'p' of type 'const int ^' holds a lifetime that is not named}} \
                // expected-note {{consider introducing a named lifetime parameter 'a'}}
  int n;
  int^ q;       // expected-error {{member 'q' of type 'int ^' holds a lifetime that is not named}} \
                // expected-note {{consider introducing a named lifetime parameter 'a'}}
};
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{33:14-33:14}:"/(a)"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{34:13-34:13}:"/a"
// CHECK-NOT: "/(a)"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{37:7-37:7}:"/a"

struct View/(a) { const int^/a r; };

// A member of a class type with one lifetime parameter.
struct Outer {
  View v; // expected-error {{member 'v' of type 'View' holds a lifetime that is not named}} \
          // expected-note {{consider introducing a named lifetime parameter 'a'}}
};
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{48:13-48:13}:"/(a)"
// CHECK: fix-it:"{{.*}}lifetime-fixits.cpp":{49:7-49:7}:"/a"

// A return type that can't be moved whole (it comes from a macro) gets no
// fix-it.
#define CONST_BORROW const int^
CONST_BORROW from_macro(const int^ x, const int^ y) safe { return x; }
// expected-error@-1 {{cannot infer the lifetime of the return type}}
// CHECK-NOT: lifetime-fixits.cpp":{58:
