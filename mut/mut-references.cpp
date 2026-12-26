// Under the safety feature, a mutable lvalue reference binds to an lvalue
// only when mutation is requested: 'mut x', '&x', or a postfix '&' before
// '.' or '->'. A non-const member function needs its object in the mutable
// context; overload resolution otherwise sees the object as const.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s 2>/dev/null | FileCheck %s --check-prefix=PRINT

#feature on safety

void f3(int& r);                  // expected-note 2 {{binding a mutable reference for the 1st argument requires 'mut' or '&'}} \
                                  // expected-note {{no known conversion from 'const int *' to 'int &'}}
void f4(const int& r);

void references(int x) {
  f3(x);                          // expected-error {{no matching function for call to 'f3'}}
  f3(&x);
  f3(mut x);
  f4(x);
  f4(&const x);
  f3(&const x);                   // expected-error {{no matching function for call to 'f3'}}
  int& r = x;                     // expected-error {{binding a mutable reference of type 'int &' to an lvalue requires 'mut' or '&'}}
  int& r2 = mut x;
  int& r3 = &x;
  f3(r2);
  f3(static_cast<int&>(x));
  int* p = &x;
  int* q = addr x;
  const int* cp = &const x;
  const int* cq = addr const x;
  f3(*p);                         // expected-error {{no matching function for call to 'f3'}}
  f3(mut *p);
  // '&x' binding a reference becomes 'x' in the mutable context.
  // PRINT-LABEL: void references(
  // PRINT: f3(mut x);
  // PRINT: f4(mut x);
  // PRINT: int *p = &x;
  // PRINT: int *q = addr x;
  // PRINT: const int *cq = addr const x;
}

struct Obj {
  const int& func() const;
  int& func();
  void reset();
  int get() const;
};

// Without 'mut', the const overload is chosen and non-const members can't be
// called.
void members(Obj obj, Obj* p) {
  static_assert(__is_same(decltype(obj.func()), const int&));
  static_assert(__is_same(decltype(mut obj.func()), int&));
  static_assert(__is_same(decltype(obj&.func()), int&));
  obj.reset();                    // expected-error {{calling non-const member function 'reset' requires the object in the mutable context; write 'mut' before the expression}}
  mut obj.reset();
  obj&.reset();
  int n = obj.get();
  p->reset();                     // expected-error {{calling non-const member function 'reset' requires the object in the mutable context; write 'mut' before the expression}}
  mut p->reset();
  p&->reset();
  static_assert(__is_same(decltype(p->func()), const int&));
  static_assert(__is_same(decltype(mut p->func()), int&));
}

struct Counter {
  int n = 0;
  void inc() { ++n; }
  // 'this' holds mutable access, as a 'self^' parameter would.
  void twice() {
    inc();
    this->inc();
    mut inc();
  }
  Counter& self() { return *this; }
  void reset(Counter& other) {
    other.inc();
    int& m = n;                   // expected-error {{binding a mutable reference of type 'int &' to an lvalue requires 'mut' or '&'}}
  }
  int value() const { return n; }
  int read() { return value(); }
};

// Forwarding references, reference variables and range-for need no 'mut'.
template<typename T> void forward(T&& t);
void exempt(int x, int (&arr)[3]) {
  forward(x);
  auto&& a = x;
  int& b = arr[0];                // expected-error {{binding a mutable reference of type 'int &' to an lvalue requires 'mut' or '&'}}
  int& c = mut arr[0];
  for (int& e : arr)
    e = 1;
}

// A copy the compiler defines binds a reference member to what the old
// object's refers to.
struct ref_member { int& r; };
void implicit_copies(int x) {
  ref_member a{&x};
  ref_member b = a;
  ref_member c = static_cast<ref_member&&>(b);
  auto l = [&x]() { return x; };
  auto m = l;
  auto n = static_cast<decltype(l)&&>(l);
}

// Outside the feature nothing changes.
#feature off safety
void legacy(int x, Obj obj) {
  f3(x);
  int& r = x;
  obj.reset();
  static_assert(__is_same(decltype(obj.func()), int&));
}
