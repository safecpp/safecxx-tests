// Programs with undefined behavior that a review of initialization found:
// matched temporaries, mutable members, virtual bases and inherited
// constructors.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety
#include <std2.h>
using std2::string;
string A() safe { return string("a"); }
struct Ms { mutable string s; };
int p01(const Ms^ x) safe { const string^ b = match(*x) -> const string^ { [z] => ^const z; }; int r = match(*x) -> int { [z] => ({ z = A(); 1; }); }; return (int)b->size(); } // expected-error 2 {{naming a mutable member of a const object is unsafe in a safe context}}
struct Vt { int k; Vt() safe : k(0) {} virtual int f() safe { return 1; } virtual ~Vt() safe {} };
struct Vu : Vt { string s; Vu() safe : s(A()) {} int f() safe override { return (int)s.size(); } };
void p20(Vt^ b) safe { int r = match(*b) -> int { r => ({ r = Vt(); 1; }); }; } // expected-error {{replacing an object that may be the base of another, of a class that has virtual functions and is not 'final', is unsafe in a safe context}}
int p03(const string^ p) safe { const string^ b = p; string^ q = (string^)p; *q = A(); return (int)b->size(); } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
struct Mt { mutable int m; };
int p22() safe { static const auto [z] = Mt{1}; z = 2; return z; } // expected-error 2 {{naming a mutable member of a const object is unsafe in a safe context}}
struct SelfC/(a) { string a; const string^/a p = ^const a; };
int p07() safe { SelfC s{.a = A()}; drp s.a; return (int)s.p->size(); } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
SelfC/static p08() safe { return SelfC{.a = A()}; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
struct BI { string b; BI(int x) safe : b(A()) {} };
struct DI : BI { using BI::BI; int d; bool f; };
int p12() safe { DI s(5); return s.d; } // expected-error {{the inherited constructor of 'DI' leaves member 'd' without a value}}
struct Vb { string a; Vb() safe : a(A()) {} };
struct Vd : virtual Vb { Vd() safe {} };
int p13() safe { Vd v; string s = rel v.a; string t = rel v.a; return 0; } // expected-error 2 {{rel operand does not refer to an owned place}}
struct Pn { string* p; int n; };
struct VP : virtual Pn { VP() safe {} }; // expected-error {{constructor does not initialize base class 'Pn'}}
int p14() safe { VP v; return v.n; }
struct Sib { int i = n + 1; int n = 3; };
int p15() safe { Sib s{}; return s.i; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
