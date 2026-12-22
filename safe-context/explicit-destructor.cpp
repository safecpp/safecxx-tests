// An explicit destructor call is unsafe, even when the destructor is safe:
// the object is destroyed again by whoever owns it. 'drp' ends an object's
// lifetime in safe code, since the compiler then knows not to destroy it.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

struct Owner { int n = 0; ~Owner() safe { } };
struct Trivial { int n = 0; };
struct Poly { virtual ~Poly() safe { } };
struct Derived : Poly { };
struct NotSafe { int n = 0; ~NotSafe(); };

void twice(Owner^ o) safe {
  o->~Owner(); // expected-error {{an explicit destructor call is unsafe in a safe context}} expected-note {{'unsafe' block}}
  o->~Owner(); // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
}

void local() safe {
  Owner o;
  o.~Owner();        // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
  o.Owner::~Owner(); // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
  Trivial t;
  t.~Trivial();      // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
}

void poly(Poly^ p, Derived^ d) safe {
  p->~Poly();       // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
  d->Poly::~Poly(); // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
}

// One error, not two, when the destructor isn't safe either.
void not_safe(NotSafe^ n) safe {
  n->~NotSafe(); // expected-error {{an explicit destructor call is unsafe}} expected-note {{'unsafe' block}}
}

// The rule is the same for every type a template is instantiated with.
template<typename T>
void destroy(T^ t) safe {
  (*t).~T(); // expected-error 2 {{an explicit destructor call is unsafe}} expected-note 2 {{'unsafe' block}}
}
template void destroy(int^) safe;   // expected-note {{in instantiation of function template specialization}}
template void destroy(Owner^) safe; // expected-note {{in instantiation of function template specialization}}

// Accepted: 'drp', an unsafe-block, an unsafe-qualified object, and code
// outside a safe context.
void accepted(Owner^ o) safe {
  Owner a;
  drp a;
  unsafe { o->~Owner(); }
  unsafe NotSafe q;
  q.~NotSafe();
}
void legacy(Owner* o) { o->~Owner(); }
