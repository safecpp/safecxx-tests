// Programs with undefined behavior that a review of the lowering to MIR found:
// matches, floating-point comparisons, leaving an expression early, receivers
// and extended temporaries.
//
// REQUIRES: safecxx-borrowck, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note,warning %s

#feature on safety
struct T {
  int v;
  explicit T(int v) safe : v(v) {}
  ~T() safe;
  const int^ get(const self^) safe { return ^self->v; }
  int foo(int) const safe { return v; }
};
struct HT/(a) { const int^/a r; HT(const int^/a r) safe : r(r) {} ~HT() safe; };
int use(const int^ r) safe;
int useh(const HT^ r) safe;
int take(T t) safe;
bool gb() safe;
void two(int^ a, int^ b) safe;
choice Num/(a) { num(long), ref(const int^/a), own(T) };

// 1. a by-name match binding used after the operand changed
int alias_variant() safe {
  int k = 1;
  Num a = .ref(^const k);
  return match (a) { .ref(x) => ({ a = .num(1234); *x; }); _ => 0; }; // expected-error {{cannot write to 'a' while it is borrowed}}
}
int alias_guard() safe {
  int k = 1;
  Num a = .ref(^const k);
  return match (a) { .ref(x) if (({ a = .num(1234); true; })) => *x; _ => 0; }; // expected-error {{cannot write to 'a' while it is borrowed}}
}
int alias_owner() safe {
  Num a = .own(T(1));
  return match (a) { .own(x) => ({ a = .num(1); x.v; }); _ => 0; }; // expected-error {{cannot write to 'a' while it is borrowed}}
}
int alias_through_borrow() safe {
  Num a = .own(T(1)); Num b = .num(1);
  const Num^ p = ^const a;
  return match (*p) { .own(x) => ({ p = ^const b; a = .num(3); x.v; }); _ => 0; }; // expected-error {{cannot write to 'a' while it is borrowed}} // expected-error {{cannot write to 'p' while it is borrowed}}
}
// 2. contradiction pruning of floating-point comparisons
int float_and(double x) safe {
  T a(1);
  if (x < -1.0 && x < -2.0) { take(rel a); take(rel a); } // expected-error {{cannot use 'a' of type 'T' after it was relocated}}
  return 2;
}
int float_or(double x) safe {
  T a(1);
  if (x >= -2.0 || x >= -1.0) return 1;
  take(rel a); take(rel a); // expected-error {{cannot use 'a' of type 'T' after it was relocated}}
  return 2;
}
int float_nan(double x) safe {
  int k;
  if (x < 5.0 || x >= 5.0) k = 1;
  return k; // expected-error {{cannot use potentially uninitialized object 'k' of type 'int'}}
}
// 3. leaving a full expression early
int leave_break() safe {
  int n = 3; const int^ q = ^const n;
  while (true) { int k = use(q = T(3).get()) + ({ break; 1; }); } // expected-error {{cannot drop a temporary while it is borrowed}}
  return *q;
}
int leave_break_if() safe {
  int n = 3; const int^ q = ^const n;
  while (true) { int k = use(q = T(3).get()) + ({ if (gb()) break; 1; }); q = ^const n; } // expected-error {{cannot drop a temporary while it is borrowed}}
  return *q;
}
int leave_return() safe {
  T t(1);
  return useh(^const HT(t.get())) + ({ take(rel t); return 1; 1; }); // expected-error {{cannot relocate 't' while it is borrowed}}
}
int leave_match_return() safe {
  T t(1);
  return match (HT(t.get())) { h => ({ take(rel t); return 1; 1; }); }; // expected-error {{cannot relocate 't' while it is borrowed}}
}
struct Tr { int v; };
int leave_match_break() safe {
  int n = 3; const int^ q = ^const n;
  while (true) { match (Tr{3}) { [^v] => ({ q = ^const *v; break; 1; }); }; } // expected-error {{a temporary goes out of scope while it is still borrowed}}
  return *q;
}
// 4. receiver of an implicit-object member function
int receiver() safe {
  T o(1); T o2(2);
  const T^ p = ^const o;
  return p->foo(({ p = ^const o2; take(rel o); })); // expected-error {{cannot relocate 'o' while it is borrowed}} // expected-error {{cannot write to 'p' while it is borrowed}}
}
// 5. destructor of a temporary extended by a borrow variable
int extended_drop() safe {
  int k = 1;
  HT^ h = ^HT(^const k);
  { int i = 2; h->r = ^const i; } // expected-error {{'i' goes out of scope while it is still borrowed}}
  return 0;
}
int extended_drop_move() safe {
  T t(1);
  const HT^ h = ^const HT(t.get());
  return take(rel t); // expected-error {{cannot relocate 't' while it is borrowed}}
}
// 6. 'this' in a default member initializer of an aggregate
struct D7/(a) { int x; const int^/a r = ^const x; };
D7/static self_borrow() safe { return D7{1}; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
struct F2/(a) { int x; int^/a r = ^x; };
int self_mut() safe { F2 a{1}; int^ p = ^a.x; two(p, mut a.r); return *p; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
struct D11 { int a = b; int b = 1; };
int self_uninit() safe { D11 q{}; return q.a; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
struct D14/(a) { const int^/a r = q; const int^/a q = r; };
int self_null() safe { D14 d{}; return *d.r; } // expected-error {{using 'this' in a default member initializer of an object that no constructor of its class checks is unsafe in a safe context}}
