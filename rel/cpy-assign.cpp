// Copy assignment from an lvalue is an implicit copy, as copy construction
// is, and needs 'cpy'. [[safety::copy]] on a class makes its copies
// implicit.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only %s 2>&1 \
// RUN:   -fdiagnostics-parseable-fixits | FileCheck %s

#feature on safety

struct String {
  String();
  String(const String&);
  String(String&&);
  String& operator=(const String&);
  String& operator=(String&&);
  ~String();
};

struct CopyAssignOnly {
  CopyAssignOnly();
  CopyAssignOnly(const CopyAssignOnly&);
  CopyAssignOnly& operator=(const CopyAssignOnly&);
  ~CopyAssignOnly();
};

// A by-value assignment parameter is copy-constructed; that copy is the one
// reported.
struct ByValue {
  ByValue();
  ByValue(const ByValue&);
  ByValue& operator=(ByValue);
  ~ByValue();
};

struct [[safety::copy]] Handle {
  Handle();
  Handle(const Handle&);
  Handle& operator=(const Handle&);
  ~Handle();
};

// The defaulted copy assignment copies the members itself.
struct Holder {
  String s;
  Holder& operator=(const Holder&) = default;
};

struct Trivial {
  int x;
};

void assign(String a, String b, CopyAssignOnly c, CopyAssignOnly d, ByValue e,
            ByValue f, Handle g, Handle h, Holder i, Holder j, Trivial k,
            Trivial l) {
  a = b; // expected-error {{implicit copy from an lvalue of type 'String' is not allowed; write 'cpy' to copy it or 'rel' to relocate it}}
  // CHECK: fix-it:"{{.*}}":{[[@LINE-1]]:7-[[@LINE-1]]:7}:"cpy "
  a = cpy b;
  a = rel b;
  b = String();
  c = d; // expected-error {{implicit copy from an lvalue of type 'CopyAssignOnly'}}
  c = cpy d; // A temporary binds the const reference; nothing is copied implicitly.
  e = f; // expected-error {{implicit copy from an lvalue of type 'ByValue'}}
  e = cpy f;
  g = h;
  Handle g2 = h;
  i = j; // expected-error {{implicit copy from an lvalue of type 'Holder'}}
  i = cpy j;
  k = l;
}

// Unevaluated operands don't copy.
static_assert(sizeof(String() = *(String*)nullptr) == sizeof(String));
decltype(String() = *(String*)nullptr) declared();

template <typename T>
void assignT(T& a, T& b) {
  a = b; // expected-error {{implicit copy from an lvalue of type 'String'}}
}
template void assignT(Handle&, Handle&);
template void assignT(String&, String&); // expected-note {{in instantiation of function template specialization 'assignT<String>' requested here}}

[[safety::copy]] int not_a_class; // expected-warning {{'safety::copy' attribute only applies to structs}}
