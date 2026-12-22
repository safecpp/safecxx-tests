// Operations on operands of 'unsafe'-qualified type are allowed in a safe
// context: pointer operations on an unsafe-qualified pointer, calls with an
// unsafe-qualified argument or object, and the construction and destruction
// of unsafe-qualified objects, including parameters declared with an
// unsafe-qualified type. The initializations of the parameters of an exempt
// call are exempt; explicit constructions in its arguments are not.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Wno-tautological-compare \
// RUN:   -Xclang -verify %s

#feature on safety

struct String {
  String(const char*);
  ~String();
  int size() const;
};

struct Node {
  int v;
};

void legacy(int x);
void legacy2(const char* s, int x);
void take(String s) safe;
void take_unsafe(unsafe String s) safe;
void take_both(unsafe String a, String b) safe;

void pointers(int* unsafe p, Node* unsafe n, int* q) safe {
  int a = *p;
  ++p;
  p++;
  --p;
  p = p + 1;
  p += 1;
  bool b = p < p;
  long d = p - p;
  int c = p[0];
  int v = n->v;
  // Incrementing or decrementing it gives an unsafe pointer too.
  int f = *p++;
  int g = *--p;
  int e = *q;   // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  ++q;          // expected-error {{pointer arithmetic is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  int h = *q++; // expected-error {{dereferencing a pointer is unsafe in a safe context}} \
                // expected-error {{pointer arithmetic is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// Only the operand's own qualifier counts: a pointer to unsafe int is not
// an unsafe-qualified pointer.
void pointee(unsafe int* p) safe {
  int a = *p;   // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

// A local copy of an unsafe-qualified pointer is not unsafe-qualified.
void copies(int* unsafe p) safe {
  int* q = p;
  auto r = p;
  int a = *q;   // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  int b = *r;   // expected-error {{dereferencing a pointer is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void calls(unsafe int u, int i) safe {
  legacy(u);
  legacy(i);       // expected-error {{calling 'legacy', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  legacy2("x", u);
}

void params() safe {
  take_unsafe("x");
  take("x");       // expected-error {{calling constructor 'String', which is not 'safe', is unsafe in a safe context}} \
                   // expected-error {{calling destructor '~String', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  take_both("a", "b"); // expected-error {{calling constructor 'String', which is not 'safe', is unsafe in a safe context}} \
                       // expected-error {{calling destructor '~String', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  // Explicitly constructing an object that is not unsafe-qualified is
  // checked even when it initializes an unsafe-qualified parameter.
  take_unsafe(String("x")); // expected-error {{calling constructor 'String', which is not 'safe', is unsafe in a safe context}} \
                            // expected-error {{calling destructor '~String', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

void objects() safe {
  unsafe String s("x");
  int n = s.size();
  String t("x"); // expected-error {{calling constructor 'String', which is not 'safe', is unsafe in a safe context}} \
                 // expected-error {{calling destructor '~String', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
  int m = t.size(); // expected-error {{calling 'size', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}

template<typename T>
void construct(const char* s) safe {
  T t(s); // expected-error {{calling constructor 'String', which is not 'safe', is unsafe in a safe context}} \
          // expected-error {{calling destructor '~String', which is not 'safe', is unsafe in a safe context}} expected-note {{wrap the statement in an 'unsafe' block}}
}
template void construct<unsafe String>(const char*) safe;
template void construct<String>(const char*) safe; // expected-note {{in instantiation of}}

struct Holder {
  unsafe String s;
  Holder() safe : s("x") {}
  ~Holder() safe {}
};

// Each call to a function that is not safe also notes where the callee is
// declared.
// expected-note@14 5 {{'String' is declared here without 'safe'}}
// expected-note@15 5 {{'~String' is declared here without 'safe'}}
// expected-note@16 {{'size' is declared here without 'safe'}}
// expected-note@23 {{'legacy' is declared here without 'safe'}}
