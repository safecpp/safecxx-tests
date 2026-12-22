// A safe function may call only safe functions, unless the call is inside
// an unsafe block.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

void legacy();
void checked() safe;

struct S {
  void legacy_member();
  void checked_member() const safe;
};

void caller(S s) safe {
  checked();
  legacy();                 // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  s.checked_member();
  mut s.legacy_member();    // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  unsafe { legacy(); }
}

void legacy_caller() {
  legacy();
  checked();                // Normal code may call safe functions.
}

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@8 {{'legacy' is declared here without 'safe'}}
// expected-note@12 {{'legacy_member' is declared here without 'safe'}}
