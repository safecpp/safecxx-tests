// Circle forms std2.h relies on:
// - 'T~is_xxx' value traits on any type, mapped onto Clang's type traits;
// - 'self' in a constructor or destructor, naming the object ('*this');
// - postfix '^' before '.' or '->', putting the object in the mutable
//   context like postfix '&'.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s 2>/dev/null | FileCheck %s

#feature on safety

struct Cls { };
struct Poly { virtual void f(); };
union U { int i; };
enum E { e0 };

static_assert(int~is_trivially_copyable && int~is_trivially_destructible);
static_assert(Cls~is_class && Cls~is_empty && Cls~is_aggregate);
static_assert(Poly~is_polymorphic && !Cls~is_polymorphic);
static_assert(U~is_union && E~is_enum && !int~is_enum);
static_assert(int~is_integral && !float~is_integral && float~is_floating_point);
static_assert(int~is_signed && !int~is_unsigned && unsigned~is_unsigned);
static_assert(int~is_send && int~is_sync);

using P = int*;
using R = int&;
static_assert(P~is_pointer && R~is_reference && R~is_lvalue_reference);

template<class T>
struct A {
  using value_type = T;
  static_assert(value_type~is_trivially_destructible);
  static constexpr bool trivial = T~is_trivially_copyable && T~is_trivially_destructible;
  A() requires(T~is_trivially_copyable) { }
  ~A() requires(T~is_trivially_destructible) = default;
  ~A() requires(!T~is_trivially_destructible) { }
};
static_assert(A<int>::trivial);
A<int> a;

static_assert(int~is_bogus); // expected-error {{unknown type trait 'is_bogus'}}

struct S {
  int x;
  int y;
  void set(self^, int v) safe { self->x = v; }
  int get(const self^) safe { return self->x; }

  // CHECK-LABEL: CXXConstructorDecl {{.*}} S 'void () safe'
  // CHECK: MemberExpr {{.*}} .x
  // CHECK-NEXT: UnaryOperator {{.*}} 'S' lvalue prefix '*'
  // CHECK-NEXT: CXXThisExpr
  S() safe : x(0), y(0) {
    self.x = 1;
    self^.set(2);
    self&.set(3);
    y = self.get();
  }
  ~S() safe {
    self.y = 0;
  }
};

template<class T>
struct Holder {
  T t;
  Holder(T v) safe : t(v) {
    self.t = v;
  }
  void reset(self^) safe {
    unsafe { self->t^.~T(); }
  }
};
Holder<int> h(1);
void use_holder(Holder<int>^ p) safe { p->reset(); }

struct Named {
  int self;
  Named() safe : self(0) {
    self = 1; // the member named 'self', not the object
  }
};

struct Plain {
  int x;
  void f() {
    self.x = 1; // expected-error {{use of undeclared identifier 'self'}}
  }
};

void caret_xor(int a, int b) {
  int c = a ^ b;
  (void)c;
}
