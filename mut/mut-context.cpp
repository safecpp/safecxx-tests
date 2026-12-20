// The mutable context: 'mut' cast-expression.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s 2>/dev/null | FileCheck %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s 2>/dev/null | FileCheck %s --check-prefix=PRINT

#feature on safety

void takeMut(int^ p) safe;        // expected-note 3 {{candidate function not viable: no known conversion from 'int' to 'int ^' for 1st argument}} \
                                  // expected-note {{candidate function not viable: no known conversion from 'const int' to 'int ^' for 1st argument}}
void takeShared(const int^ p) safe;

char pick(int^) safe;
long pick(const int^) safe;

struct Base { int b; };
struct Derived : Base { int d; };
void takeBase(Base^) safe;

struct Bits { int f : 3; };

// Standard conversions bind a mutable borrow to an lvalue only in the
// mutable context; a shared borrow binds either way.
void conversions(int x, Derived d, Bits bits) safe {
  takeMut(mut x);
  takeMut(x);                     // expected-error {{no matching function for call to 'takeMut'}}
  takeShared(x);
  takeShared(mut x);
  int^ p = mut x;
  *p = 1;
  takeBase(mut d);
  takeMut(mut (x));
  takeMut((mut x));
  takeMut(mut bits.f);            // expected-error {{no matching function for call to 'takeMut'}}
}

// In the mutable context a mutable borrow is preferred to a shared one.
void ranking(int x) safe {
  static_assert(__is_same(decltype(pick(x)), long));
  static_assert(__is_same(decltype(pick(mut x)), char));
}

void constant(const int c) safe {
  takeMut(mut c);                 // expected-error {{no matching function for call to 'takeMut'}}
}

struct V {
  int n;
  void set(self^, int v) safe { self->n = v; } // expected-note {{passing argument to parameter 'self' here}}
  char kind(self^) safe;
  long kind(const self^) safe;
  char operator[](self^, int) safe;
  long operator[](const self^, int) safe;
  auto at/(a)(self^/a, int i) safe -> int^/a;
  auto at/(a)(const self^/a, int i) safe -> const int^/a;
  void both(self^, int^ p) safe;  // expected-note {{passing argument to parameter 'p' here}}
};

// A 'self^' member function needs an object in the mutable context (or a
// borrow); 'mut' prefers 'self^' to 'const self^' overloads.
void members(V v, const V cv) safe {
  mut v.set(1);
  v.set(2);                       // expected-error {{calling non-const member function 'set' requires the object in the mutable context}}
  mut cv.set(3);                  // expected-error {{cannot initialize a parameter of type 'V ^' with an rvalue of type 'const V ^'}}
  static_assert(__is_same(decltype(v.kind()), long));
  static_assert(__is_same(decltype(mut v.kind()), char));
  static_assert(__is_same(decltype(v[0]), long));
  static_assert(__is_same(decltype(mut v[0]), char));
  // CHECK-LABEL: FunctionDecl {{.*}} members
  // CHECK: CallExpr {{.*}} 'void'
  // CHECK-NEXT: ImplicitCastExpr
  // CHECK-NEXT: DeclRefExpr {{.*}} 'set'
  // CHECK-NEXT: UnaryOperator {{.*}} 'V ^' prefix '^'
  // CHECK-NEXT: ParenExpr {{.*}} 'V' lvalue mut
  // CHECK-NEXT: DeclRefExpr {{.*}} 'v' 'V'
  // PRINT-LABEL: void members(
  // PRINT: mut v.set(1);
}

// The context covers the postfix and unary operators of the cast-expression,
// but not call arguments, subscripts or the operands of binary operators.
void scope(V a, V b, int x) safe {
  const int^ r = b.at(0);
  *mut a.at(*b.at(0)) = 1;        // b.at is the shared overload
  int y = *r;
  mut a.both(x);                  // expected-error {{cannot initialize a parameter of type 'int ^' with an lvalue of type 'int'}}
  mut takeMut(x);                 // expected-error {{no matching function for call to 'takeMut'}}
}

// Instantiation keeps the mutable context.
template<typename T>
void fill(T v) safe {
  mut v.set(1);
  v.set(2);                       // expected-error {{calling non-const member function 'set' requires the object in the mutable context}}
}
template void fill<V>(V) safe;         // expected-note {{in instantiation of function template specialization 'fill<V>' requested here}}

// 'mut' is the keyword only before an operand; otherwise it is a name.
void names() safe {
  int mut = 0;
  mut = 1;
  mut++;
  int y = mut + 1;
  int z = mut;
}
