// Borrow checking of calls to member functions with 'self' parameters.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
struct V {
  int x;
  auto get/(a)(self^/a) safe -> int^/a;
  void set(self^, int v) safe;
  int read(const self^) safe;
};
void ok(V^ v) safe {
  v.set(1);
  v.set(2);          // reborrow ends after each call
  int n = v.read();
}
void bad(V^ v) safe {
  int^ p = v.get();  // expected-note {{mutable borrow of '*v' created here}}
  v.set(1);          // expected-error {{cannot mutably borrow '*v' while it is mutably borrowed}}
  *p = 2;            // expected-note {{borrow later used here, through 'p'}}
}
void bad2(V^ v) safe {
  int^ p = v.get();  // expected-note {{mutable borrow of '*v' created here}}
  int n = v.read();  // expected-error {{cannot borrow '*v' while it is mutably borrowed}}
  *p = 2;            // expected-note {{borrow later used here, through 'p'}}
}
