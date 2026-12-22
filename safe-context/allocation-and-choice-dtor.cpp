// Safe-context rules needed by std2.h, as in Circle 226:
//  - a choice's implicit destructor destroys only its payloads, so it is
//    safe when their destructors are (its storage union is not destroyed);
//  - the replaceable global allocation functions are safe to call; the
//    constructor a new-expression calls is still checked;
//  - offsetting an unsafe-qualified pointer gives an unsafe-qualified
//    operand, so a call taking 'p + n' is exempt like one taking 'p'.
// Unlike Circle, other allocation functions (placement new at a plain
// pointer, class-specific operator new) are checked like any call.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <new>

struct R {
  int x;
  ~R() safe { }
};

struct U {
  U();
  ~U() safe { }
};

struct Unsafe {
  ~Unsafe() { } // expected-note {{'~Unsafe' is declared here without 'safe'}}
};

template<class T>
choice opt {
  none,
  some(T)
};

choice plain {
  none,
  some(R)
};

choice bad {
  none,
  some(Unsafe)
};

template<class T>
opt<T> make(T t) safe { return .some(rel t); }

void choices() safe {
  opt<R> a = .some(R{1});
  plain b = .some(R{2});
  opt<R> c = make(R{3});
  opt<int> d = .none;
}

void bad_choice() safe {
  bad e = .none; // expected-error {{destroying 'bad' is unsafe in a safe context, because it calls '~Unsafe', which is not 'safe'}} expected-note {{wrap the statement in an 'unsafe' block}}
}

struct S {
  static void* operator new(decltype(sizeof 0));
};

void allocate(int* plainp, int* unsafe p) safe {
  int* a = new int(1);
  int* b = new(std::nothrow) int(2);
  int* c = new int[3];
  U* u = new U; // expected-error {{calling constructor 'U', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  new(plainp) int(4); // expected-error {{calling allocation function 'operator new', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  new(p) int(5);
  S* s = new S; // expected-error {{calling allocation function 'operator new', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

template<class T>
void write(T* unsafe p, unsigned long n, T x, T y) safe {
  __rel_write(p + n, rel x);
  __rel_write(p - 1, rel y);
}

void writes(int* unsafe p, int* plainp) safe {
  write(p, 2, 1, 2);
  __rel_write(1 + p, 1);
  int* q = p + 1;
  __rel_write(q, 1); // expected-error {{calling '__rel_write', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  __rel_write(plainp + 1, 1); // expected-error {{calling '__rel_write', which is not 'safe', is unsafe in a safe context}} expected-error {{pointer arithmetic is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@22 {{'U' is declared here without 'safe'}}
// expected-note@61 {{'operator new' is declared here without 'safe'}}
