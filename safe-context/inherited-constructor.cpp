// An inherited constructor initializes the base class it comes from; every other
// base class and member needs a value of its own.
//
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

struct B { int b; B(int x) safe : b(x) {} };
struct missing : B { using B::B; int d; };
struct filled : B { using B::B; int d = 1; };
struct plain { int p; };
struct other_base : B, plain { using B::B; };
struct legacy { int u; legacy(int x) : u(x) {} };
struct from_legacy : legacy { using legacy::legacy; };

int f1() safe { missing s(5); return s.d; } // expected-error {{the inherited constructor of 'missing' leaves member 'd' without a value}}
int f2() safe { filled s(5); return s.d; }
int f3() safe { other_base s(5); return s.p; } // expected-error {{the inherited constructor of 'other_base' leaves base class 'plain' without a value}}
int f4() safe { from_legacy s(5); return s.u; } // expected-error {{calling constructor 'legacy', which is not 'safe', is unsafe in a safe context}}
