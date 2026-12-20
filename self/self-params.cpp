// 'self' parameters: explicit object parameters naming the enclosing class.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s 2>/dev/null | FileCheck %s

#feature on safety

struct S {
  int x;

  // CHECK: CXXMethodDecl {{.*}} get 'int (const S ^) safe'
  // CHECK-NEXT: ParmVarDecl {{.*}} self this 'const S ^'
  int get(const self^) safe { return self->x; }
  // CHECK: CXXMethodDecl {{.*}} get2 'int (const S ^) safe'
  int get2(self const^) safe { return self->x; }
  // CHECK: CXXMethodDecl {{.*}} set 'void (S ^, int) safe'
  void set(self^, int v) // expected-note {{passing argument to parameter 'self' here}}
     safe { self->x = v; }
  // CHECK: CXXMethodDecl {{.*}} take 'int (S) safe'
  int take(self) safe { return self.x; }
  template<typename T> void tmpl(self^, T) safe { }
  // CHECK: CXXMethodDecl {{.*}} first 'auto /(a)(S ^/a) safe -> int ^/a'
  auto first/(a)(self^/a) safe -> int^/a { return ^self->x; }

  // Calls on a borrow pass the borrow itself to 'self^' and look through it
  // for 'const self^' and 'self'.
  void calls(self^) safe {
    self.set(1);
    self->set(2);
    int a = self.get();
    int b = self->get2();
    int c = self.take();
    self.tmpl(3);
    int ^r = self.first();
    *r = a + b + c;
  }
};

void use(S^ s, const S^ cs, S v) safe {
  s.set(1);
  int a = s.get();
  int b = cs.get();
  int c = v.get();             // implicit shared borrow of 'v'
  int d = v.take();
  cs.set(2);                   // expected-error {{cannot initialize a parameter of type 'S ^' with an rvalue of type 'const S ^'}}
  v.set(3);                    // expected-error {{calling non-const member function 'set' requires the object in the mutable context}}
  int e = s.x + cs->x;
}

template<typename T>
struct Box {
  T value;
  // CHECK: CXXMethodDecl {{.*}} get 'const T ^(const Box<T> ^) safe'
  const T^ get(const self^) safe;
  void put(self^, T v) safe { self->value = v; }
};

template<typename T>
const T^ Box<T>::get(const self^) safe { return ^const self->value; }

struct Out {
  int n;
  void bump(self^) safe;
};
// CHECK: CXXMethodDecl {{.*}} parent {{.*}} bump 'void (Out ^) safe'
void Out::bump(self^) safe { self->n = self->n + 1; }

void use_templates(Box<int>^ b, Out^ o) safe {
  b.put(1);
  const int^ r = b.get();
  int n = *r;
  o.bump();
}

// 'self' is a contextual keyword: elsewhere it is an ordinary name.
struct T {
  int self;
  int f(int self) { return self; }
};
void free_fn(int self);
