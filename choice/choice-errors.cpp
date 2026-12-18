// Invalid choice declarations. 'default' is allowed only on an alternative
// without a payload (the draft's rule; Circle 226 accepts it on any). A
// choice may not have non-static data members, user-declared constructors,
// virtual functions or base classes (Circle 226 accepts all but bases);
// these are deliberate restrictions that can be relaxed later.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

choice Dup {
  a, // expected-note {{previous definition is here}}
  a, // expected-error {{redefinition of 'a'}}
};

choice TwoDefaults {
  default a, // expected-note {{'default' alternative 'a' is here}}
  default b, // expected-error {{choice 'TwoDefaults' has more than one 'default' alternative}}
};

choice DefaultPayload {
  default a(int), // expected-error {{a 'default' choice alternative cannot have a payload}}
  b,
};

choice SameAsChoice {
  SameAsChoice, // expected-error {{member 'SameAsChoice' has the same name as its class}}
};

struct Incomplete; // expected-note {{forward declaration of 'Incomplete'}}
struct Abstract { virtual void f() = 0; }; // expected-note {{unimplemented pure virtual method 'f' in 'Abstract'}}
choice BadPayloads {
  v(void), // expected-error {{choice alternative 'v' cannot have a payload of void type 'void'}}
  fn(int()), // expected-error {{choice alternative 'fn' cannot have a payload of function type 'int ()'}}
  inc(Incomplete), // expected-error {{choice alternative 'inc' has incomplete payload type 'Incomplete'}}
  abs(Abstract), // expected-error {{choice alternative 'abs' has abstract payload type 'Abstract'}}
  unbounded(int[]), // expected-error {{choice alternative 'unbounded' has incomplete payload type 'int[]'}}
  two(int, void), // expected-error {{tuple element 1 cannot have void type 'void'}} \
                  // expected-note {{in instantiation of template class '(int, void)' requested here}}
};

choice Recursive { // expected-note {{definition of 'Recursive' is not complete until the closing '}'}}
  self_(Recursive), // expected-error {{choice alternative 'self_' has incomplete payload type 'Recursive'}}
};

choice { a, b } unnamed; // expected-error {{a choice type must have a name}}

struct Base { };
choice WithBase : Base { a, b }; // expected-error {{a choice type cannot have a base class}}

choice Members {
  a, b;
  int data; // expected-error {{a choice type cannot have a non-static data member}}
  Members(int); // expected-error {{a choice type cannot have a user-declared constructor}}
  template<class T> Members(T, T); // expected-error {{a choice type cannot have a user-declared constructor}}
  virtual void f(); // expected-error {{a choice type cannot have a virtual function}}
  union { int u; }; // expected-error {{a choice type cannot have a non-static data member}}
};

choice NameClash {
  a; // expected-note {{previous definition is here}}
  void a(); // expected-error {{redefinition of 'a' as different kind of symbol}}
};

choice Kinds; // expected-note {{previous use is here}}
struct Kinds { }; // expected-error {{use of 'Kinds' with tag type that does not match previous declaration}}

choice MissingComma { a b }; // expected-error {{expected ',' or ';'}}

// Payloads that depend on template parameters are checked when the
// template is instantiated.
template<class T>
choice Opt {
  default none,
  some(T), // expected-error {{choice alternative 'some' cannot have a payload of void type 'void'}}
};
Opt<int> fine;
Opt<void> *bad; // no instantiation needed for a pointer
static_assert(sizeof(Opt<void>)); // expected-note {{in instantiation of template class 'Opt<void>' requested here}}

// Naming an alternative through a member access is its payload, so the
// alternative needs one (choice-payload-access.cpp; construction is tested
// in choice-construct.cpp).
choice Expr { a, b(int) };
void use_alternatives(Expr e) {
  e.a; // expected-error {{choice alternative 'a' has no payload to name}}
}

// In a safe context 'choice' is a keyword, so it can't name a variable.
int choice = 1; // expected-error {{declaration of anonymous choice must be a definition}} \
                // expected-warning {{declaration does not declare anything}}
