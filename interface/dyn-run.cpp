// 'dyn I' behind borrows and pointers: conversions from different types, calls
// through the method table with every kind of argument and result, default
// methods, template and builtin impls, the '+ send' and '+ sync' markers, and
// objects that hold borrows.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fno-exceptions %s -o %t.exe
// RUN: %t.exe
// RUN: %safecxx -std=c++20 -fno-exceptions -O2 %s -o %t.opt.exe
// RUN: %t.opt.exe
// RUN: %safecxx -std=c++20 -fexceptions -g -c %s -o %t.o
// RUN: %safecxx -std=c++20 -fno-exceptions -g %s -o %t.debug.exe
// RUN: %t.debug.exe

#feature on safety

struct Big { long a, b, c, d; };

int live = 0;
int destroyed = 0;

// Counts its destructions.
struct Token {
  int id;
  explicit Token(int i) safe : id(i) { unsafe { live += 1; } }
  ~Token() safe { unsafe { live -= 1; destroyed += 1; } }
};

interface shape {
  int area(const self^) safe;
  // Calls the impl's method, whatever the type is.
  int twice(const self^) safe { return self.area() * 2; }
  void grow(self^, int by) safe;
  Big big(const self^, Big b, double d) safe;
  _Complex double cplx(const self^, _Complex double z) safe;
  int eat(const self^, Token t) safe;
  Token make(const self^, int id) safe;
  const int^ field(const self^) safe;
};

struct Square { int w; };
struct Circle { char pad; int r; };
template<class T> struct Box { T x; };

impl Square : shape {
  int area(const self^) safe override { return self->w * self->w; }
  void grow(self^, int by) safe override { self->w += by; }
  Big big(const self^, Big b, double d) safe override {
    return Big{b.a + self->w, b.b, b.c, (long)d};
  }
  _Complex double cplx(const self^, _Complex double z) safe override {
    return z + z;
  }
  int eat(const self^, Token t) safe override { return t.id + self->w; }
  Token make(const self^, int id) safe override { return Token(id + self->w); }
  const int^ field(const self^) safe override { return ^const self->w; }
};

impl Circle : shape {
  int area(const self^) safe override { return 3 * self->r * self->r; }
  int twice(const self^) safe override { return -1; }
  void grow(self^, int by) safe override { self->r += 2 * by; }
  Big big(const self^, Big b, double d) safe override { return b; }
  _Complex double cplx(const self^, _Complex double z) safe override {
    return z;
  }
  int eat(const self^, Token t) safe override { return t.id; }
  Token make(const self^, int id) safe override { return Token(id); }
  const int^ field(const self^) safe override { return ^const self->r; }
};

template<class T>
impl Box<T> : shape {
  int area(const self^) safe override { return (int)self->x; }
  void grow(self^, int by) safe override { self->x = (T)(self->x + by); }
  Big big(const self^, Big b, double d) safe override { return b; }
  _Complex double cplx(const self^, _Complex double z) safe override {
    return z;
  }
  int eat(const self^, Token t) safe override { return 0; }
  Token make(const self^, int id) safe override { return Token(id); }
  const int^ field(const self^) safe override {
    static const int none = 0;
    return ^const none;
  }
};

interface get {
  int value(const self^) safe;
};
impl int : get {
  int value(const self^) safe override { return *self; }
};
struct Holder/(a) {
  const int^/a p;
};
impl Holder : get {
  int value(const self^) safe override { return *self->p; }
};

int area_of(const dyn shape^ s) safe { return s->area(); }
void grow_it(dyn shape^ s, int by) safe { mut s->grow(by); }
int value_of(const dyn get^ g) safe { return g->value(); }

// A template constrained on the interface takes a 'dyn shape' too.
template<class T>
int generic_area(const T^ t) safe { return t->shape::area(); }

struct View/(a) {
  const dyn shape^/a s;
  int area(const self^) safe { return self->s->area(); }
};

int shared(const dyn shape + send + sync^ s) safe {
  return area_of(s);
}

int check() safe {
  Square s{3};
  Circle c{'x', 2};
  Box<short> b{5};

  if (area_of(^const s) != 9) return 1;
  if (area_of(^const c) != 12) return 2;
  if (area_of(^const b) != 5) return 3;

  // Mutable: the object itself changes.
  grow_it(^s, 1);
  if (s.w != 4) return 4;
  grow_it(^c, 1);
  if (c.r != 4) return 5;

  // Defaults, and one that is overridden.
  const dyn shape^ p = ^const s;
  if (p->twice() != 32) return 6;
  p = ^const c;
  if (p->twice() != -1) return 7;

  // Through the interface's name, and in a template.
  if (p->shape::area() != 48) return 8;
  if (generic_area(p) != 48) return 9;
  if (generic_area(^const s) != 16) return 10;

  // Different types in one array.
  const dyn shape^ all[3] = {^const s, ^const c, ^const b};
  int total = 0;
  for (int i : 3) total += all[i]->area();
  if (total != 16 + 48 + 5) return 11;

  // In a member.
  View v{^const s};
  if (v.area() != 16) return 12;

  if (shared(^const s) != 16) return 13;

  // Arguments and results in memory.
  p = ^const s;
  Big r = p->big(Big{1, 2, 3, 4}, 7.5);
  if (r.a != 5 || r.b != 2 || r.c != 3 || r.d != 7) return 14;
  _Complex double z = p->cplx(1.5);
  unsafe { if (__real__ z != 3.0 || __imag__ z != 0.0) return 15; }
  if (*p->field() != 4) return 16;

  // An impl for int, and an object that holds a borrow.
  int n = 21;
  if (value_of(^const n) != 21) return 17;
  Holder h{^const n};
  if (value_of(^const h) != 21) return 18;
  return 0;
}

// Each object passed or returned by value is destroyed once.
int check_tokens() safe {
  Square s{3};
  const dyn shape^ p = ^const s;
  {
    Token t(10);
    if (p->eat(rel t) != 13) return 30;
    Token u = p->make(4);
    if (u.id != 7) return 31;
    unsafe { if (live != 1 || destroyed != 1) return 32; }
  }
  unsafe { if (live != 0 || destroyed != 2) return 33; }
  return 0;
}

// Raw pointers.
int check_pointers() {
  Square s{3};
  Circle c{'x', 2};
  const dyn shape* p = &s;
  if (p->area() != 9) return 40;
  const dyn shape* q = &s;
  if (p != q) return 41;
  q = &c;
  if (p == q) return 42;
  const dyn shape* null = nullptr;
  if (null) return 43;
  if (null != nullptr) return 44;
  if (sizeof(p) != 2 * sizeof(void*)) return 45;
  if (area_of(^const *p) != 9) return 46;
  return 0;
}

int main() {
  if (int r = check()) return r;
  if (int r = check_tokens()) return r;
  return check_pointers();
}
