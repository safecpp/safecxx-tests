// Invalid choice constructions. Checked against Circle build 226, which
// reports the same errors (with different wording).
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety

choice C { a, b(int) }; // expected-note 2 {{choice 'C' has no 'default' alternative}}

void errors(C val) {
  C x1 = C::a; // expected-error {{choice alternative 'a' must be called to construct 'C'}}
  C x2 = C::b; // expected-error {{choice alternative 'b' must be called to construct 'C'}}
  C x3 = C::b(1, 2); // expected-error {{excess elements in scalar initializer}}
  C x4 = C::b(1.5); // expected-error {{type 'double' cannot be narrowed to 'int' in initializer list}} \
                    // expected-note {{insert an explicit cast to silence this issue}} \
                    // expected-warning {{implicit conversion from 'double' to 'int' changes value from 1.5 to 1}}
  C x5 = .a(1); // expected-error {{choice alternative 'a' has no payload; its argument list must be empty}}
  C x6 = C::c(); // expected-error {{no member named 'c' in 'C'}}
  C x7 = .c; // expected-error {{'c' is not an alternative of choice 'C'}}
  int i = .a; // expected-error {{'.a' cannot initialize 'int', which is not a choice type}}
  auto x8 = .a; // expected-error {{cannot determine the choice type of '.a'}}
  C x9; // expected-error {{call to implicitly-deleted default constructor of 'C'}}
  C x10 { }; // expected-error {{call to implicitly-deleted default constructor of 'C'}}
  (void)val.a; // expected-error {{choice alternative 'a' has no payload to name}}
  (void)&C::a; // expected-error {{choice alternative 'a' must be called to construct 'C'}}
}

void take(C); // expected-note {{candidate function not viable: no known conversion from '<choice alternative type>' to 'C' for 1st argument}}
void take(int); // expected-note {{candidate function not viable: no known conversion from '<choice alternative type>' to 'int' for 1st argument}}
void overloads() {
  take(.c); // expected-error {{no matching function for call to 'take'}}
}

// Reference payloads follow the rules for binding references: under safety
// a mutable reference to an lvalue needs 'mut'.
choice Ref { r(int &) };
void reference(int i) {
  Ref r = Ref::r(i); // expected-error {{binding a mutable reference of type 'int &' to an lvalue requires 'mut' or '&'}}
}

// A choice is a constant when its payload is; see choice-constant.cpp.
int run_time(); // expected-note {{declared here}}
constexpr C k = C::b(1);
constexpr C not_constant = C::b(run_time()); // expected-error {{constexpr variable 'not_constant' must be initialized by a constant expression}} \
  // expected-note {{non-constexpr function 'run_time' cannot be used in a constant expression}}

template<class T> choice Opt { default none, some(T) };
// The payload of a '.a(args)' in a template is checked on instantiation.
template<class T> Opt<int> make_int(T t) {
  return .some(t); // expected-error {{type 'double' cannot be narrowed to 'int' in initializer list}} \
                   // expected-note {{insert an explicit cast to silence this issue}}
}
Opt<int> fine = make_int(1);
Opt<int> bad = make_int(1.5); // expected-note {{in instantiation of function template specialization 'make_int<double>' requested here}}
