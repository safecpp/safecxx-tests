// A constructor initializes every member before the object is used: its
// members start without a value, reading one before it is written is an
// error, using 'this' itself (a member function call) needs every member,
// and so does the end of the constructor. A defaulted default constructor
// that would leave a member without a value can't default-initialize.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Pair { int a, b; }; // expected-note {{base class 'Pair' declared here; initialize it in the constructor's member initializer list}}
struct Empty {};
union Raw { int i; float f; };
struct Named { Named() safe {} };

class ReadsBeforeWrite {
  int x; // expected-note {{'x' declared here}}
public:
  ReadsBeforeWrite() safe {
    int v = x; // expected-error {{cannot use uninitialized object 'x' of type 'int'}}
    x = v;
  }
};

class LeavesMember {
  int y; // expected-note {{member 'y' declared here; give it a default member initializer or initialize it in the constructor}}
public:
  LeavesMember() safe {} // expected-error {{constructor does not initialize member 'y'}}
  int get(const self^) safe { return self->y; }
};

class AssignsInBody {
  int x, y;
  Pair p;
public:
  AssignsInBody() safe {
    x = 1;
    y = 2;
    p.a = 3;
    p.b = 4;
  }
};

class OnOnePath {
  int x; // expected-note {{member 'x' declared here}}
public:
  OnOnePath(bool b) safe {
    if (b)
      x = 1;
  } // expected-error {{constructor may not initialize member 'x'}}
};

class CallsTooEarly {
  int x; // expected-note {{member 'x' is not initialized there}}
  void touch() safe {}
public:
  CallsTooEarly() safe {
    touch(); // expected-error {{cannot use 'this' before every member is initialized}}
    x = 1;
  }
  CallsTooEarly(int v) safe : x(v) { touch(); }
};

class Delegates {
  int x;
public:
  Delegates(int v) safe : x(v) {}
  Delegates() safe : Delegates(0) {}
};

class NeedsNothing {
  int x = 0;
  Named n;
  Empty e;
  Raw r;
public:
  NeedsNothing() safe {}
};

class Derived : Pair {
public:
  Derived() safe {} // expected-error {{constructor does not initialize base class 'Pair'}}
};

// A non-trivial defaulted default constructor leaves 'n' indeterminate.
class Defaulted {
  Named s;
  int n; // expected-note 2 {{member 'n' declared here}}
public:
  int get(const self^) safe { return self->n; }
};

void default_init() safe {
  Defaulted d; // expected-error {{default-initializing 'Defaulted' leaves member 'n' without a value; value-initialize it with '{}'}}
  Defaulted z{};
  int k = z.get();
}

class HoldsDefaulted {
  Defaulted d;
public:
  HoldsDefaulted() safe {} // expected-error {{default-initializing 'Defaulted' leaves member 'n' without a value}}
};
