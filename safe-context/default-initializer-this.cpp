// A default member initializer that is part of an aggregate initialization or a
// defaulted constructor belongs to no body that the borrow checker checks, so
// there 'this' can only be used to read a scalar member that has a value already.
//
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

struct later { int a = b; int b = 1; };
struct borrows/(a) { int x; const int^/a r = ^const x; };
struct calls { int a = get(); int b = 1; int get() safe { return b; } };
struct earlier { int a = 1; int b = a; int c = this->a + b; };
struct defaulted { int a = b; int b = 1; defaulted() = default; };
struct inherits_scalar { int n = 2; int m = n * 2; inherits_scalar() = default; };
// The members of a class with a constructor of its own are checked in it.
struct checked { int a = 1; int b = a; checked() safe {} };

int f1() safe { later s{}; return s.a; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
int f2() safe { borrows s{1}; return *s.r; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
int f3() safe { calls s{}; return s.a; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
int f4() safe { earlier s{}; return s.c; }
int f5() safe { defaulted s; return s.a; } // expected-error {{calling constructor 'defaulted', which is not 'safe', is unsafe in a safe context}}
int f6() safe { inherits_scalar s; return s.m; }
int f7() safe { checked s; return s.b; }
int f8() safe { later s{.a = 1}; return s.a; }
int f9() safe { later s(1); return s.a; }
