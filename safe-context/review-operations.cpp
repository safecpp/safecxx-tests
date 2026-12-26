// Programs with undefined behavior that a review of the safe context found.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety
void legacy(int x);
struct B { int b; };
struct D : B { int d; };
enum E { A0, A1 };
extern int zz() safe __attribute__((weak));
void takes(int* p) safe __attribute__((nonnull));
void cl(int* p);
struct [[gnu::packed]] P { char c; int x; };
struct Sib { int a = b; int b = 1; };
struct BI { int b; BI(int x) safe : b(x) {} };
struct DI : BI { using BI::BI; int d; };
struct VB { int v; };
struct VD : virtual VB { VD() safe {} }; // expected-error {{constructor does not initialize base class 'VB'}}
struct Pure { virtual int f() safe = 0; int g() safe { return f(); } Pure() safe { g(); } };
struct F { int m() safe { return 1; } };
struct Rr { int& r; };
struct Fl { int n; int a[]; };
struct Cv { mutable int m; };

int k01() safe { auto f = reinterpret_cast<void (*)(int) safe>(&legacy); f(1); return 0; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int k02() safe { auto f = (int (*)(long) safe)(12345L); return f(1); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int k03(int* p) safe { return *__builtin_bit_cast(int^, p); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
bool k04() safe { return __builtin_bit_cast(bool, (char)7); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
E k05(int x) safe { return static_cast<E>(x); }
int k06() safe { void (*f)(int) safe = nullptr; f(1); return 0; }
int k07(F f) safe { int (F::*pm)() safe = nullptr; return (mut f.*pm)(); }
int k08(int x) safe { [[assume(x > 3)]]; return x; } // expected-error {{an assumption that nothing checks is unsafe in a safe context}}
int k09(int* p) safe { __atomic_store_n(p, 1, 0); return __atomic_load_n(p, 0); } // expected-error 2 {{an atomic operation through a pointer is unsafe in a safe context}}
int k10(int n) safe { int a[n]; return 0; } // expected-error {{declaring a variable-length array is unsafe in a safe context}}
int k11() safe { int x __attribute__((cleanup(cl))) = 1; return x; } // expected-error {{a construct that the borrow checker does not follow yet is unsafe in a safe context}}
int k12() safe { P p{1, 2}; int^ b = mut p.x; return *b; } // expected-error {{borrowing a member of a packed class, which may not be aligned for its type, is unsafe in a safe context}}
int g13(const int^ b) safe;
int k13(const int^ b) safe { int x = 1; [[clang::musttail]] return g13(^x); } // expected-error {{a 'musttail' call, which ends the lifetimes of local variables before it, is unsafe in a safe context}}
void k14() safe { takes(nullptr); }
__attribute__((naked)) int k15() safe { } // expected-error {{safe function 'k15' can reach its end without returning a value}}
int k16() safe { Sib s{}; return s.a; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
int k17() safe { DI s(5); return s.d; } // expected-error {{the inherited constructor of 'DI' leaves member 'd' without a value}}
int k18() safe { VD s; return s.v; }
int k19() safe { return zz(); }
Rr k20() safe { int x = 1; return Rr{mut x}; }
int k21() safe { return k20().r; } // expected-error {{using a legacy reference is unsafe in a safe context}}
int^/static k22(int^/static p) safe { int^/static q = __builtin_bit_cast(int^/static, p); return q; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int k23(int^ p) safe { int^ q = __builtin_bit_cast(int^, p); *p = 1; *q = 2; return *p; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void k24(const int^ p) safe { int^ q = (int^)p; *q = 1; } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
int k25(int i) safe { return *reinterpret_cast<int^&>(i); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int k26(B b) safe { return static_cast<D&>(b).d; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int k27() safe { const int x = 1; const_cast<int&>(x) = 2; return x; } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
int k28(const Fl^ f, int i) safe { return f->a[i]; } // expected-error {{subscripting an array whose length isn't part of its type is unsafe in a safe context}}
int k29(__builtin_va_list ap) safe { return __builtin_va_arg(ap, int); } // expected-error {{reading an argument passed through '...' is unsafe in a safe context}}
