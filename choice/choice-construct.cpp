// Constructing a choice: 'C::a(args)', or '.a(args)' where the choice type
// comes from the initialization (a variable, a return value, a function or
// constructor argument, a payload). The payload is direct-list-initialized
// from the arguments. A 'default' alternative makes the choice
// default-constructible. Checked against Circle build 226.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s \
// RUN:   | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s \
// RUN:   | FileCheck %s --check-prefix=DUMP
// expected-no-diagnostics

#feature on safety

choice C { a, b(int) };
struct S { S(int, int); };
choice WithClass { none, s(S), l(long) };

// PRINT-LABEL: void qualified()
// PRINT: C x = C::a();
// PRINT: C y = C::b(1);
// PRINT: WithClass w = WithClass::s(1, 2);
// PRINT: WithClass v = WithClass::l(3);
// DUMP-LABEL: FunctionDecl {{.*}} qualified
// DUMP: SafeCxxChoiceExpr {{.*}} 'C' a index 0
// DUMP: SafeCxxChoiceExpr {{.*}} 'C' b index 1
// DUMP-NEXT: InitListExpr {{.*}} 'int'
// DUMP-NEXT: IntegerLiteral {{.*}} 'int' 1
// DUMP: SafeCxxChoiceExpr {{.*}} 'WithClass' s index 1
// DUMP-NEXT: CXXTemporaryObjectExpr {{.*}} 'S' 'void (int, int)' list
void qualified() {
  C x = C::a();
  C y = C::b(1);
  WithClass w = WithClass::s(1, 2);
  WithClass v = WithClass::l(3);
}

// PRINT-LABEL: void implicit_form(C c)
// PRINT: C x = .a;
// PRINT: C y = .b(2);
// PRINT: C z = .b();
// PRINT: x = .b(3);
// DUMP-LABEL: FunctionDecl {{.*}} implicit_form
// DUMP: SafeCxxChoiceExpr {{.*}} 'C' .a index 0
// DUMP: SafeCxxChoiceExpr {{.*}} 'C' .b index 1
// DUMP: SafeCxxChoiceExpr {{.*}} 'C' .b index 1
// DUMP-NEXT: InitListExpr {{.*}} 'int'
void implicit_form(C c) {
  C x = .a;
  C y = .b(2);
  C z = .b();
  x = .b(3);
}

C ret_a() { return .a; }
C ret_b(int i) { return C::b(i); }

void take(C);
void take_ref(const C &);
void overloaded(C);
void overloaded(int);
struct HasCtor { HasCtor(C); };
void arguments() {
  take(.a);
  take(.b(4));
  take_ref(.b(5));
  overloaded(.a);
  HasCtor h(.b(6));
  HasCtor g = HasCtor(.a);
}

// A choice payload can be constructed with the implicit form.
choice Outer { x, inner(C) };
Outer nested() { return .inner(.b(7)); }

// A reference payload binds to the argument; under safety, binding a
// mutable reference to an lvalue needs 'mut'.
choice Ref { none, r(int &) };
void reference(int i) {
  Ref r = Ref::r(mut i);
}

// The 'default' alternative is selected by the default constructor.
choice D { x(int), default none };
static_assert(__is_constructible(D));
static_assert(!__is_constructible(C));
void defaulted() {
  D d;
  D e { };
  D f = D();
}

// Templates: the payload is initialized when the template is instantiated.
template<class T> choice Opt { default none, some(T) };
template<class T> Opt<T> make(T t) { return .some(t); }
template<class T> Opt<T> make_qualified(T t) { return Opt<T>::some(t); }
template<class T> Opt<T> make_none() { Opt<T> o = .none; return o; }
void use_templates() {
  Opt<int> a = make(1);
  Opt<long> b = make_qualified(2L);
  Opt<char> c = make_none<char>();
  Opt<int> d = Opt<int>::some(3);
}
