// Calls a safe context accepts without 'unsafe {}', as in Circle 226:
//  - 'x[i; unsafe]' of a class calls the 'operator[](..., no_runtime_check)'
//    overload even when it is not 'safe' (proposal/unsafe_bounds.cxx); the
//    same overload named explicitly is still checked;
//  - initializing an unsafe-qualified parameter is exempt, including the
//    default arguments of the constructor it calls ('const A& = A()', as
//    std::string(const char*) has; proposal/unsafe2.cxx).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

namespace std2 {
struct no_runtime_check {};
}

struct Vec {
  int data[4];
  int^ operator[](self^, unsigned i) safe;
  int^ operator[](self^, unsigned i, std2::no_runtime_check) noexcept;
};

void subscripts(Vec v, unsigned i) safe {
  mut v[i; unsafe] += 1;
  mut *v.operator[](i, std2::no_runtime_check{}) += 1; // expected-error {{calling 'operator[]', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  mut v[i] += 1;
}

struct Alloc {
  Alloc();
  ~Alloc();
};

struct Str {
  Str(const char*, const Alloc& = Alloc());
  ~Str();
};

void take(unsafe Str s) safe;
void take_plain(Str s) safe;

void default_args() safe {
  take("unsafe parameter");
  take_plain("plain"); // expected-error {{calling constructor 'Str', which is not 'safe', is unsafe in a safe context}} \
                       // expected-error {{calling constructor 'Alloc', which is not 'safe', is unsafe in a safe context}} \
                       // expected-error {{calling destructor '~Alloc', which is not 'safe', is unsafe in a safe context}} \
                       // expected-error {{calling destructor '~Str', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@20 {{'operator[]' is declared here without 'safe'}}
// expected-note@30 {{'Alloc' is declared here without 'safe'}}
// expected-note@31 {{'~Alloc' is declared here without 'safe'}}
// expected-note@35 {{'Str' is declared here without 'safe'}}
// expected-note@36 {{'~Str' is declared here without 'safe'}}
