// `cpy x` copies x explicitly. Under safety, copying an lvalue of a type
// that isn't trivially copyable needs `cpy`, or `rel` to relocate instead.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s \
// RUN:   2>/dev/null | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s --check-prefix=FIXIT

#feature on safety

struct S {
  S();
  S(const S&);
  ~S();
};
struct Pair {
  int x, y;
};
struct Holder {
  S s;
};

void take(S s);
S global;

// CHECK-LABEL: void copies(
// CHECK: S c = cpy a;
// CHECK: take(cpy a);
void copies(S a, Pair p, int i, Holder h) {
  S b = a; // expected-error {{implicit copy from an lvalue of type 'S' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  // FIXIT: fix-it:"{{.*}}":{[[@LINE-1]]:9-[[@LINE-1]]:9}:"cpy "
  S c = cpy a;
  S d{a}; // expected-error {{implicit copy from an lvalue of type 'S'}}
  take(a); // expected-error {{implicit copy from an lvalue of type 'S'}}
  take(cpy a);
  take(S());
  Pair q = p;
  int j = i;
  int k = cpy i;
  S e = cpy S();
  // The member copy in Holder's implicit copy constructor isn't reported.
  Holder h2 = h; // expected-error {{implicit copy from an lvalue of type 'Holder'}}
  Holder h3 = cpy h;
  S f = rel a;
}

S return_param(S s) {
  return s; // The implicit move makes this an xvalue.
}

S return_global() {
  return global; // expected-error {{implicit copy from an lvalue of type 'S'}}
}

void loops(S (&arr)[2]) {
  for (S x : arr) // expected-error {{implicit copy from an lvalue of type 'S'}}
    (void)x;
  for (const S& x : arr)
    (void)x;
}

// Copyability tests don't copy.
static_assert(__is_constructible(S, S&));
void unevaluated(S a) {
  using T = decltype(S(a));
  (void)sizeof(S(a));
}

template <typename T>
T dup(const T& t) {
  return cpy t;
}
template <typename T>
T dup_implicit(const T& t) {
  T x = t; // expected-error {{implicit copy from an lvalue of type 'S'}}
  return x;
}
void templates(S a, int i) {
  S b = dup(a);
  int j = dup_implicit(i);
  S c = dup_implicit(a); // expected-note {{in instantiation of function template specialization 'dup_implicit<S>' requested here}}
}

// A class may copy its members in a user-written copy constructor; the
// copies are explicit there too.
struct Wrapper {
  S s;
  Wrapper(const Wrapper& o) : s(o.s) {} // expected-error {{implicit copy from an lvalue of type 'S'}}
  Wrapper(Wrapper& o, int) : s(cpy o.s) {}
};

// `cpy` is a keyword only before an operand.
int cpy = 1;
int names() { return cpy + 1; }

// Copies made during constant evaluation, such as converting a template
// argument of class type, aren't run-time copies.
struct Lit {
  int n;
  constexpr Lit(int n) : n(n) {}
  constexpr Lit(const Lit& o) : n(o.n) {}
};
template <Lit L> int value() { return L.n; }
constexpr Lit lit{3};
int template_argument() { return value<lit>(); }
