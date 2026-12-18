// A call on an object outside the mutable context chooses the const one of
// a const/non-const pair of member functions. When that makes a later
// conversion or assignment fail, a note at the call says so and carries a
// 'mut' fix-it, which selects the non-const overload.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only \
// RUN:   -fdiagnostics-parseable-fixits %s 2>&1 | FileCheck %s

#feature on safety

struct Element;
struct Node {
  Element* ToElement();
  const Element* ToElement() const;
  Node* First();
  const Node* First() const;
  char* Begin();
  const char* Begin() const;
};

struct Handle {
  explicit Handle(Node* n); // expected-note {{candidate constructor not viable: 1st argument ('const Node *') would lose const qualifier}}
  Handle(const Handle&); // expected-note {{candidate constructor not viable: no known conversion from 'const Node *' to 'const Handle' for 1st argument}}
};

struct Table {
  int& operator[](int);
  const int& operator[](int) const; // expected-note {{function 'operator[]' which returns const-qualified type 'const int &' declared here}}
};

Element* conditional(Node* n) {
  return n ? n->ToElement() : nullptr; // expected-error {{cannot initialize return object of type 'Element *' with an rvalue of type 'const Element *'}} \
    // expected-note {{the const overload of 'ToElement' is called because its object is not in the mutable context; write 'mut' to call the non-const overload}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:14-[[@LINE-2]]:14}:"mut "
}

Handle handle(Node* n) {
  return Handle(n->First()); // expected-error {{no matching conversion for functional-style cast from 'const Node *' to 'Handle'}} \
    // expected-note {{the const overload of 'First' is called because its object is not in the mutable context; write 'mut' to call the non-const overload}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:17-[[@LINE-2]]:17}:"mut "
}

char* address(Node* n) {
  return &*n->Begin(); // expected-error {{cannot initialize return object of type 'char *' with an rvalue of type 'const char *'}} \
    // expected-note {{the const overload of 'Begin' is called because its object is not in the mutable context; write 'mut' to call the non-const overload}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:12-[[@LINE-2]]:12}:"mut "
}

void assign(Table t) {
  t[1] = 2; // expected-error {{cannot assign to return value because function 'operator[]' returns a const value}} \
    // expected-note {{the const overload of 'operator[]' is called because its object is not in the mutable context; write 'mut' to call the non-const overload}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-2]]:3-[[@LINE-2]]:3}:"mut "
}

// With 'mut' each compiles.
Element* fixed_conditional(Node* n) { return n ? mut n->ToElement() : nullptr; }
Handle fixed_handle(Node* n) { return Handle(mut n->First()); }
char* fixed_address(Node* n) { return &*mut n->Begin(); }
void fixed_assign(Table t) { mut t[1] = 2; }

// Only a call with a non-const sibling gets the note.
struct OnlyConst { const int* Get() const; };
int* only_const(OnlyConst* o) {
  return o->Get(); // expected-error {{cannot initialize return object of type 'int *' with an rvalue of type 'const int *'}}
}
