// `rel x` relocates an owned place into a new value and `drp x` destroys it
// now. The operand must be an owned place: a local variable or parameter
// that isn't a reference, or a field or base subobject of one.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s 2>/dev/null \
// RUN:   | FileCheck %s

#feature on safety

struct Pair {
  int x, y;
};
struct Derived : Pair {
  int z;
};
struct Owner {
  int a;
  ~Owner();
};
union U {
  int i;
  float f;
};
struct WithRef {
  int &r;
};

Pair global{1, 2}; // expected-note {{an owned place is a local variable or parameter, or a subobject of one; 'global' is not a local variable}}

int* make();
Pair& pair_ref();

// CHECK-LABEL: void owned(
// CHECK: int a = rel i;
// CHECK: Pair q = rel p;
// CHECK: int b = rel q.x;
// CHECK: drp d;
void owned(int i, Pair p, Derived d) {
  int a = rel i;
  Pair q = rel p;
  int b = rel q.x;
  int c = rel (q).y;
  Pair base = rel static_cast<Pair&>(d); // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the operand does not name a variable or a subobject of one}}
  drp d;
}

void base_subobject(Derived d) {
  int z = rel d.z;
  int x = rel d.x; // A field of the base subobject.
}

void not_owned(int* p, Pair& r, int (&arr)[3], int n) {
  int a = rel *p; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a dereference of 'int *'}}
  int b = rel r; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'r' is a reference}}
  int c = rel r.x; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'r' is a reference}}
  int local[3] = {1, 2, 3};
  int d = rel local[n]; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a subscript of 'int[3]'}}
  int d2 = rel local[3]; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a subscript of 'int[3]'}}
  int d3 = rel arr[1]; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'arr' is a reference}}
  int e = rel global.x; // expected-error {{rel operand does not refer to an owned place}}
  Pair f = rel pair_ref(); // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a call returning 'Pair &'}}
  int g = rel 5; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the operand does not name a variable or a subobject of one}}
  drp *p; // expected-error {{drp operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a dereference of 'int *'}}
}

void special(Owner o, U u, WithRef w, Pair p) {
  int a = rel o.a; // expected-error {{cannot relocate a subobject of 'Owner', which has a user-provided destructor}}
  drp o.a; // expected-error {{cannot drop a subobject of 'Owner', which has a user-provided destructor}}
  Owner o2 = rel o;
  int i = rel u.i; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place is a member of union 'U'}}
  int r = rel w.r; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'r' is a reference}}
  auto [x, y] = p;
  int bx = rel x; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'x' is a structured binding}}
  int arr[2] = {1, 2};
  auto arr2 = rel arr; // expected-error {{relocation of an object of array type 'int[2]' is not supported}}
  static int s = 0;
  int t = rel s; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-2 {{'s' is not a local variable}}
}

void captures() {
  int v = 1;
  auto l = [v]() { return rel v; }; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{'v' is captured from an enclosing function}}
}

// The operand is checked again when a template is instantiated.
template <typename T>
T take(T t) {
  return rel t;
}
template <typename T>
T take_deref(T* t) {
  return rel *t; // expected-error {{rel operand does not refer to an owned place}}
  // expected-note@-1 {{the place involves a dereference of 'int *'}}
}
int use_templates(int* p) {
  return take(1) + take_deref(p); // expected-note {{in instantiation of function template specialization 'take_deref<int>' requested here}}
}

// `rel` and `drp` are keywords only before an operand (a name, a literal,
// '(', '*', '::', 'this' or a named cast); `drp(x)` is a drop.
int rel = 1;
int drp = 2;
int names() {
  int r = rel;
  return r + drp;
}

// A pack expansion relocates each element.
int sum(int a, int b);
template <typename... Ts>
int relocate_all(Ts... ts) {
  return sum(rel ts...);
}
int use_pack() { return relocate_all(1, 2); }
