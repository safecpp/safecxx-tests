// Errors for Circle's tuple and array slices, 'x.[b:e]', and a slice that
// survives a precompiled header in a template.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 -x c++-header -Xclang -emit-pch -DPCH %s -o %t/slice.pch
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -include-pch -Xclang %t/slice.pch \
// RUN:   -DPCH -Xclang -ast-print %s | FileCheck %s

#feature on safety

#if defined(PCH) && !defined(HEADER)
#define HEADER
// CHECK: return f(t.[1:N]...);
// CHECK: return f(t.1, t.2);
template<int N, class T, class F>
int apply_from_1(T t, F f) safe {
  return f(t.[1:N] ...);
}
#elif defined(PCH)
static int add2(int a, int b) safe { return a + b; }
int pch_use() safe {
  (int, int, int) t { 1, 2, 3 };
  return apply_from_1<3>(t, add2);
}
#else

static int add2(int a, int b) safe { return a + b; } // #add2
(int, int) make() safe;

void errors() safe {
  (int, int) t { 1, 2 };
  int i = 0; // #i
  add2(i.[:] ...);  // expected-error {{cannot slice an expression of type 'int'; only tuples and arrays can be sliced}}
  add2(t.[3:] ...); // expected-error {{slice bound 3 is out of range for a tuple of 2 elements}}
  add2(t.[-4:] ...); // expected-error {{slice bound -4 is out of range for a tuple of 2 elements}}
  add2(t.[2:1] ...); // expected-error {{slice begins at element 2, after it ends at element 1}}
  add2(make().[:] ...); // expected-error {{the sliced tuple must be an lvalue}}
  add2(t.[i:] ...); // expected-error {{expression is not an integral constant expression}} \
                    // expected-note {{read of non-const variable 'i'}}
                    // expected-note@#i {{declared here}}
  add2(t.[:]);      // expected-error {{expression contains an unexpanded parameter pack}}
  add2(t.[:1] ...); // expected-error {{no matching function for call to 'add2'}}
                    // expected-note@#add2 {{candidate function not viable: requires 2 arguments, but 1 was provided}}
}

// A slice expands along with the template's own packs.
template<class... Ts>
int packs((Ts...,) t, Ts... ts) safe {
  return add2((t.[:] + ts) ...);
}
int use_packs() safe {
  return packs<int, int>((1, 2), 3, 4);
}

template<class T>
int too_many(T t) safe {
  return add2(t.[:] ...); // expected-error {{no matching function for call to 'add2'}}
                          // expected-note@#add2 {{candidate function not viable: requires 2 arguments, but 3 were provided}}
}
int use_too_many() safe {
  return too_many((1, 2, 3)); // expected-note {{in instantiation of}}
}

template<int B, class T>
int bad_bound(T t) safe {
  return (0 + ... + t.[B:]); // expected-error {{slice bound 5 is out of range for a tuple of 2 elements}}
}
int use_bad_bound() safe {
  return bad_bound<5>((1, 2)); // expected-note {{in instantiation of}}
}

#endif
