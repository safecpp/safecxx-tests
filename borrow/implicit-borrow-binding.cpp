// Implicit shared borrows in template deduction and of temporaries, overload
// ranking between borrow and by-value parameters, and 'X(const X^)' as the
// copy constructor. Semantics checked against Circle 226.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -S -emit-llvm -DCODEGEN -o - %s | FileCheck %s

#feature on safety

// 'const T^' deduces T from a non-borrow argument, lvalue or prvalue, the
// way 'const T&' does.
template<class T, class U>
bool eq(const T^ t, const U^ u) safe { return *t == *u; }

// A prvalue binds to 'const T^' through a temporary; a borrowed class
// prvalue too.
struct R {
  int n;
  int a(const self^) safe { return 1; }
  int a(self) safe { return 2; }
  int b(const self^) safe { return 3; }
};
int h(const R^ r) safe { return r->n; }

// An implicit borrow of an lvalue beats passing by value; a borrow of a
// temporary loses to it.
int f(int) safe { return 10; }
int f(const int^) safe { return 20; }

// '.' through a borrow names a member of the borrowed class inside an
// instantiated template ('self.get()' used to crash in getNamingClass).
template<class T>
struct holder {
  T v;
  const T^ get(const self^) safe { return ^self->v; }
  const T^ via(const self^) safe { return self.get(); }
};

// 'X(const X^)' is the copy constructor: no implicit copy or move
// constructor is declared and the class is not trivially copyable.
struct bc {
  int x;
  bc() safe : x{-1} { }
  bc(const bc^ rhs) safe : x{rhs->x} { }
};
static_assert(!__is_trivially_copyable(bc));
struct plain { int x; };
static_assert(__is_trivially_copyable(plain));

#ifdef CODEGEN

// CHECK-LABEL: define {{.*}}@_Z5callsv(
// CHECK: call {{.*}}@_Z2eqIiiEbU6borrowKT_U6borrowKT0_(
// CHECK: call {{.*}}@_Z2eqIiiEbU6borrowKT_U6borrowKT0_(
// CHECK: call {{.*}}@_Z1hU6borrowK1R(
// CHECK: call {{.*}}@_ZNH1R1aES_(
// CHECK: call {{.*}}@_ZNH1R1bEU6borrowKS_(
// CHECK: call {{.*}}@_ZNH1R1aEU6borrowKS_(
// CHECK: call {{.*}}@_Z1fU6borrowKi(
// CHECK: call {{.*}}@_Z1fi(
int calls() safe {
  int x = 1;
  bool e = eq(x, 1) && eq(2, 2);
  int r = h(R{4}) + R{1}.a() + R{1}.b();
  R l{2};
  r += l.a();
  r += f(x) + f(5);
  holder<int> hd{7};
  r += *hd.via();
  return e ? r : 0;
}

#else

void errors() safe {
  int x = 1;
  int^ m = 5;       // expected-error {{cannot initialize a variable of type 'int ^' with an rvalue of type 'int'}}
  bc a;
  bc b = a;         // expected-error {{implicit copy from an lvalue of type 'bc' is not allowed}}
  bc c = cpy a;
}

#endif
