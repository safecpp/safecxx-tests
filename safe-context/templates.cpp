// Dependent operations in a safe template are checked when instantiated.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

template <class T>
int deref(T p) safe {
  return *p;                 // expected-error-re {{{{.*}}unsafe{{.*}}}} expected-note {{wrap the statement in an 'unsafe' block}}
}

struct Box {
  int v;
  int operator*() const safe { return v; }
};

int use(int* raw, Box b) safe {
  int a = deref(b);          // Box::operator* is safe: OK.
  int c = deref(raw);        // expected-note-re {{{{.*}}in instantiation{{.*}}}}
  return a + c;
}
