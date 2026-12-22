// A call from a safe function to a function that is not safe gets a note at
// the callee's declaration. When that declaration is the callee's only one,
// is its definition, and the definition performs only safe operations, the
// note offers a fix-it declaring it 'safe': after the exception
// specification, or else after the parameter list and its qualifiers.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -fdiagnostics-parseable-fixits %s 2>&1 | grep '" safe"' | FileCheck %s --implicit-check-not=fix-it:

#feature on safety

int declared(int x); // expected-note {{'declared' is declared here without 'safe'}}

int add(int a, int b) { return a + b; } // expected-note {{'add' is declared here without 'safe'; its definition performs only safe operations, so it can be declared 'safe'}}

int deref(int* p) { return *p; } // expected-note {{'deref' is declared here without 'safe'}}

int quiet(int a) noexcept { return a; } // expected-note {{can be declared 'safe'}}

struct S {
  int n;
  int get() const { return n; }      // expected-note {{can be declared 'safe'}}
  int take() && { return n; }        // expected-note {{can be declared 'safe'}}
  virtual int over() { return n; }   // expected-note {{'over' is declared here without 'safe'}}
};

int twice(int a);                    // expected-note {{'twice' is declared here without 'safe'}}
int twice(int a) { return a * 2; }

template<class T>
T ident(T t) { return t; }           // expected-note {{'ident<int>' is declared here without 'safe'}}

int user(int* p, S s) safe {
  int r = 0;
  r = declared(r); // expected-error {{calling 'declared', which is not 'safe', is unsafe in a safe context}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = add(r, 1);   // expected-error {{calling 'add', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = deref(p);    // expected-error {{calling 'deref', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = quiet(r);    // expected-error {{calling 'quiet', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = s.get();     // expected-error {{calling 'get', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = (rel s).take(); // expected-error {{calling 'take', which is not 'safe'}} \
                      // expected-note {{wrap the statement in an 'unsafe' block}}
  r = twice(r);    // expected-error {{calling 'twice', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  r = ident(r);    // expected-error {{calling 'ident<int>', which is not 'safe'}} \
                   // expected-note {{wrap the statement in an 'unsafe' block}}
  return r;
}

int virt(S^ s) safe {
  return s->over(); // expected-error {{calling 'over', which is not 'safe'}} \
                    // expected-note {{wrap the statement in an 'unsafe' block}}
}

// CHECK-DAG: fix-it:"{{.*}}":{14:22-14:22}:" safe"
// CHECK-DAG: fix-it:"{{.*}}":{18:26-18:26}:" safe"
// CHECK-DAG: fix-it:"{{.*}}":{22:18-22:18}:" safe"
// CHECK-DAG: fix-it:"{{.*}}":{23:16-23:16}:" safe"
