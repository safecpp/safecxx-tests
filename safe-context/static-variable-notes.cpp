// The suggestion that comes with each reason a static or thread_local
// variable can't be named in safe code.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

int make();
struct Plain { int a; Plain(int x) safe : a(x) { } };
struct Dtor { int a = 0; constexpr Dtor() safe { } ~Dtor() safe; };

const int runtime = make(); // expected-note {{make it a static variable of a function or a 'std2::lazy_lock', which are initialized when they are first used}}
extern const int later; // expected-note {{declare it 'constinit' if its initializer is a constant expression}}
thread_local const Dtor per_thread; // expected-note {{put the value in a 'std2::local_key'}}
thread_local const int thread_runtime = make(); // expected-note {{put the value in a 'std2::local_key'}}

int f() safe {
  int a = runtime; // expected-error {{naming 'runtime' is unsafe in a safe context: its initializer isn't a constant expression}} expected-note {{wrap the statement in an 'unsafe' block}}
  int b = later; // expected-error {{naming 'later' is unsafe in a safe context: it has no initializer in this translation unit so far}} expected-note {{wrap the statement in an 'unsafe' block}}
  int c = per_thread.a; // expected-error {{naming 'per_thread' is unsafe in a safe context: it is destroyed when its thread ends}} expected-note {{wrap the statement in an 'unsafe' block}}
  int d = thread_runtime; // expected-error {{naming 'thread_runtime' is unsafe in a safe context: its initializer isn't a constant expression}} expected-note {{wrap the statement in an 'unsafe' block}}
  return a + b + c + d;
}
