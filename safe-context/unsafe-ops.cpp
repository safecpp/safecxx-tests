// Operations that make a safe context ill-formed, per the "The safe context"
// section of the draft (third_party/safe-cpp/proposal/draft.md), and their
// exemption inside unsafe blocks. Pointer dereference and calls are covered
// in unsafe-deref.cpp and calls.cpp.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

#include <cstddef>

union U { int i; float f; };

int global_mutable = 0;
const int global_const = 0;
thread_local int tls = 0;

struct M {
  mutable int m;
  int plain;
  int read_mutable() const safe {
    return m;                                // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  }
  int read_plain() const safe {
    return plain;
  }
};

void legacy_reference(int& r) safe {
  r = 1;                                     // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void pointer_offset(int* p) safe {
  int* q = p + 1;                            // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  ++p;                                       // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  p++;                                       // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  int x = p[3];                              // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void pointer_difference_and_relational(int* p, int* q) safe {
  ptrdiff_t d = p - q;                       // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  bool lt = p < q;                           // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  bool ge = p >= q;                          // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  bool eq = p == q;                          // Equality is not on the list: OK.
}

int union_read(U u) safe {
  return u.i;                                // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}

int statics() safe {
  int a = global_mutable;                    // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  int b = tls;                               // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  static int local_static = 0;
  int c = local_static;                      // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
  return a + b + c + global_const;           // Naming a const static is OK.
}

void inline_asm() safe {
  asm("nop");                                // expected-error-re {{{{.*}}unsafe{{.*}}}}
}

int unsafe_block_exempts(int* p, U u) safe {
  unsafe {
    ++p;
    ptrdiff_t d = p - p;
    int x = p[4] + u.i + global_mutable;
    asm("nop");
  }
  return x + (int)d;                         // unsafe blocks do not open a scope.
}

void unsafe_block_ends(int* p) safe {
  unsafe { *p = 1; }
  *p = 2;                                    // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}
