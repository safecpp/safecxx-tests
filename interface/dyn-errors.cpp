// What 'dyn I' refuses: interfaces that can't be called without the type,
// uses that need the object's size, and conversions without an impl.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify \
// RUN:   -Xclang -verify-ignore-unexpected=note %s

#feature on safety

interface assoc { typename item; item get(const self^) safe; };
interface by_value { void consume(self) safe; };
interface returns_self { self_type copy(const self^) safe; };
interface takes_self { bool same(const self^, const self_type^ o) safe; };
interface has_template { template<class T> void f(const self^, T t) safe; };
interface has_static { static int make() safe; };

void f1(const dyn assoc^ x);        // expected-error {{interface 'assoc' can't be used with 'dyn': it has the associated type 'assoc::item'}}
void f2(const dyn by_value^ x);     // expected-error {{interface 'by_value' can't be used with 'dyn': it doesn't take 'self' by borrow: 'by_value::consume'}}
void f3(const dyn returns_self^ x); // expected-error {{interface 'returns_self' can't be used with 'dyn': it uses 'self_type' apart from 'self': 'returns_self::copy'}}
void f4(const dyn takes_self^ x);   // expected-error {{interface 'takes_self' can't be used with 'dyn': it uses 'self_type' apart from 'self': 'takes_self::same'}}
void f5(const dyn has_template^ x); // expected-error {{interface 'has_template' can't be used with 'dyn': it can't be called without knowing the type, since it is a template: 'has_template::f'}}
void f6(const dyn has_static^ x);   // expected-error {{interface 'has_static' can't be used with 'dyn': it can't be called without knowing the type, since it is static: 'has_static::make'}}

interface get {
  int value(const self^) safe;
  void set(self^, int v) safe;
};
interface other { void g(const self^) safe; };
struct A { int x; };
extern "C" int yn(int, double); // Close to 'dyn', which is not a misspelling of it.
struct B { int x; };
struct D : A {};
impl A : get {
  int value(const self^) safe override { return self->x; }
  void set(self^, int v) safe override { self->x = v; }
};

void marker(const dyn get + other^ x); // expected-error {{only 'send' and 'sync' can follow '+' in a 'dyn' type, not 'other'}}

dyn get global;               // expected-error {{the size of 'dyn get' isn't known when compiling}}
struct M { dyn get g; };      // expected-error {{the size of 'dyn get' isn't known when compiling}}
void by_val(dyn get g) {}     // expected-error {{the size of 'dyn get' isn't known when compiling}}
int size = sizeof(dyn get);   // expected-error {{the size of 'dyn get' isn't known when compiling}}

void replace(dyn get^ x, dyn get^ y) safe {
  *x = *y; // expected-error {{no viable overloaded '='}}
}

// Conversions.
void conversions(A a, B b, D d, const A ca) safe {
  const dyn get^ p = ^const a;
  const dyn get^ q = ^const b; // expected-error {{cannot initialize}}
  // A base's impl isn't the derived type's.
  const dyn get^ r = ^const d; // expected-error {{cannot initialize}}
  dyn get^ s = ^a;
  dyn get^ t = ^const ca; // expected-error {{cannot initialize}}
  const dyn other^ u = p; // expected-error {{cannot initialize}}
  const dyn get^ v = s;
  const dyn get + send^ w = p; // expected-error {{cannot initialize}}
  const dyn get + send^ x = ^const a;
  p = x;
}

// A mutating method needs a mutable borrow.
void statement(A a) {
  dyn get* q = &a;
  dyn get + send* r = &a;
}
void constness(const dyn get^ p) safe {
  p->set(1); // expected-error {{cannot initialize a parameter of type 'dyn get ^' with an rvalue of type 'const dyn get ^'}}
}

// 'send' and 'sync' are only what was written.
template<class T> requires (T~is_send) void need_send(T^ t) safe;
void markers(dyn get^ a, dyn get + send^ b) safe {
  need_send(a); // expected-error {{no matching function}}
  need_send(b);
}

// A pointer that is not send can't become 'dyn get + send'.
struct P { int* p; };
impl P : get {
  int value(const self^) safe override { return 0; }
  void set(self^, int v) safe override {}
};
void not_send(P^ p) safe {
  dyn get^ ok = p;
  dyn get + send^ bad = p; // expected-error {{cannot initialize}}
}

// The two words can't be split or made from one.
void casts(const dyn get* p, void* v, A* a) {
  void* w = (void*)p; // expected-error {{cannot convert between 'dyn' pointer type}}
  auto q = (const dyn get*)v; // expected-error {{cannot convert between 'dyn' pointer type}}
  auto r = reinterpret_cast<const A*>(p); // expected-error {{cannot convert between 'dyn' pointer type}}
  auto s = (const dyn get*)a;
}


// Names after '->' that aren't methods of the interface.
void members(const dyn get^ p, const dyn get* q) {
  p->nothing(); // expected-error {{no member named 'nothing' in 'const dyn get'}}
  p->nothing<int>(); // expected-error 1+{{}}
  p->other::g(); // expected-error {{'dyn get' does not implement interface 'other'}}
  p->A::value(); // expected-error {{the size of 'dyn get' isn't known}}
  bool less = p->value() < 3;
  q->~A(); // expected-error {{the size of 'dyn get' isn't known}}
}

// A borrow of a class with virtual functions may refer to an object of a
// derived class, and doesn't show what that holds.
struct V { virtual ~V() safe {} };
struct W final : V {};
impl V : get { int value(const self^) safe override { return 1; } void set(self^, int v) safe override {} };
impl W : get { int value(const self^) safe override { return 1; } void set(self^, int v) safe override {} };
void derived_object(V^ v, const V^ cv, W^ w) safe {
  dyn get^ a = ^*v;
  dyn get + send^ b = v; // expected-error {{cannot initialize}}
  const dyn get + sync^ c = cv; // expected-error {{cannot initialize}}
  dyn get + send + sync^ d = w;
}

// 'dyn' is an ordinary name where no interface follows it, and a declaration
// of that name hides the keyword.
int dyn = 3;
int use_dyn() { return dyn + 1; }
struct dynamic { int dyn; };
