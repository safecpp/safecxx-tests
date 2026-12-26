// Casts whose result may not be a valid value of its type, or that take 'const'
// off a borrow, are unsafe in a safe context. So are the uses of a reference
// that no variable names: nothing says how long what it refers to lives.
//
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety

void legacy(int x);
struct B { int b; int get() safe; };
struct D : B { int d; int more() safe; };
enum class flag : bool { off, on };
enum class color : unsigned char { red, green };
struct plain { int a; float b; };
struct padded { char c; int n; };
struct guarded { guarded() safe; private: int n; };
struct holder/(a) { int^/a b; };

// Functions.
void f1() safe { auto f = reinterpret_cast<void (*)(int) safe>(&legacy); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void f2() safe { auto f = (void (*)(int) safe)(&legacy); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void f3(long n) safe { auto f = (void (*)(int) safe)(n); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void f4() safe { auto f = __builtin_bit_cast(void (*)(int) safe, &legacy); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void f5() safe { auto f = static_cast<int (B::*)() safe>(&D::more); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
void f6() safe { int (D::*f)() safe = &B::get; }
void f7() safe { unsafe { auto f = (void (*)(int) safe)(&legacy); } }

// Bit casts.
auto b1/(a)(int^/a unused, long n) safe -> int^/a { return __builtin_bit_cast(int^, n); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int^ b2(int^ p) safe { return __builtin_bit_cast(int^, p); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
bool b3(char c) safe { return __builtin_bit_cast(bool, c); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
flag b4(char c) safe { return __builtin_bit_cast(flag, c); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
guarded b5(int n) safe { return __builtin_bit_cast(guarded, n); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
long b6(padded p) safe { return __builtin_bit_cast(long, p); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
unsigned b7(float f) safe { return __builtin_bit_cast(unsigned, f); }
plain b8(long n) safe { return __builtin_bit_cast(plain, n); }
color b9(char c) safe { return __builtin_bit_cast(color, c); }

// 'const'.
void c1(const int^ p) safe { int^ q = (int^)p; } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
void c2(const int^ p) safe { using T = int^; int^ q = T(p); } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
void c3(const int^ p) safe { const_cast<int&>(*p) = 1; } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
int c4() safe { const int x = 1; const_cast<int&>(x) = 2; return x; } // expected-error {{a cast that removes 'const' is unsafe in a safe context}}
const int^ c5(int^ p) safe { return (const int^)p; }

// Places of another type.
int p1(int i) safe { return (int)reinterpret_cast<float&>(i); } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int p2(B b) safe { return static_cast<D&>(b).d; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int p3(B b) safe { return ((D&)b).d; } // expected-error {{a cast that gives a value a type it may not be valid for is unsafe in a safe context}}
int p4(D d) safe { return static_cast<B&>(d).b; }

// References.
int& gives() safe;
struct ref_member { int& r; };
struct ref_method { int n; int& get() safe; ref_method& operator+=(int) safe; };
int r1() safe { return gives(); } // expected-error {{using a legacy reference is unsafe in a safe context}}
void r2() safe { gives() = 1; } // expected-error {{using a legacy reference is unsafe in a safe context}}
int r3(ref_member r) safe { return r.r; } // expected-error {{using a legacy reference is unsafe in a safe context}}
void r4(ref_member r) safe { r.r = 1; } // expected-error {{using a legacy reference is unsafe in a safe context}}
int r5(ref_method m) safe { return mut m.get(); } // expected-error {{using a legacy reference is unsafe in a safe context}}
void r6(ref_method m) safe { gives(); mut m.get(); mut m += 1; }
int& r7() safe { return gives(); }
void r8() safe { int& r = gives(); }
ref_member r9(ref_member r) safe { return cpy r; }
int r10(int x) safe { return static_cast<int&&>(x); }
