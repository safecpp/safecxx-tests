// A class defined where the safety feature is off was written for C++'s
// moves and may point into itself, so unless it is trivially copyable its
// bytes can't be relocated: 'rel' of such an object, or of an object that
// holds one, is an error. An 'unsafe'-qualified object or member is
// relocated as bytes on its author's word, and a by-value parameter is moved
// from with the move constructor.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

// Points into itself, as a string with a small buffer does.
struct SelfRef {
  int v;
  int *p;
  SelfRef();
  SelfRef(SelfRef &&) noexcept;
  ~SelfRef();
};

struct Plain {
  int a;
  int *p;
};

#feature on safety

struct Holds {
  SelfRef s; // expected-note {{member 's' has type 'SelfRef', a class defined without the safety feature that is not trivially copyable; qualify the member 'unsafe' if its bytes can be relocated}}
  int n = 0;
};

struct Vouched {
  SelfRef unsafe s;
  int n = 0;
};

void locals() {
  SelfRef a;
  SelfRef b = rel a; // expected-error {{cannot relocate an object of type 'SelfRef': the class is defined without the safety feature and is not trivially copyable, so it may point into itself; move it with 'std::move', or qualify the object 'unsafe' if its bytes can be relocated}}

  Holds h;
  Holds g = rel h; // expected-error {{cannot relocate an object of type 'Holds', which is pinned}}

  (SelfRef, int) t = (SelfRef(), 1);
  (SelfRef, int) u = rel t; // expected-error {{cannot relocate an object of type '(SelfRef, int)', which is pinned}} expected-note@-1 {{member '0' has type 'SelfRef'}}
}

void accepted() {
  // A trivially copyable class has no pointer into itself to break.
  Plain p{1, nullptr};
  Plain q = rel p;

  Vouched v;
  Vouched w = rel v;

  SelfRef unsafe x;
  SelfRef y = rel x;

  // Destroying is not relocating.
  SelfRef d;
  drp d;
}

// A by-value parameter is moved from with the move constructor.
SelfRef param(SelfRef s) { return rel s; }
