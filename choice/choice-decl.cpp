// Choice type declarations: a list of alternatives, each with an optional
// payload type, at most one of them 'default'; member functions, static
// members and nested types may follow the list after a ';'. 'choice' is a
// keyword only where '#feature on safety' is in effect.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-print %s \
// RUN:   | FileCheck %s --check-prefix=PRINT
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s \
// RUN:   | FileCheck %s --check-prefix=DUMP
// expected-no-diagnostics

// Before the feature is on, 'choice' is an ordinary identifier.
int choice = 1;

#feature on safety

// An enum-like choice: alternatives without payloads.
// PRINT: choice C1 {
// PRINT-NEXT: A,
// PRINT-NEXT: B,
// PRINT-NEXT: C;
// PRINT-NEXT: };
choice C1 {
  A, B, C,
};

// A payload for each alternative.
// PRINT: choice C2 {
// PRINT-NEXT: i8(signed char),
// PRINT-NEXT: i32(int);
// PRINT-NEXT: };
choice C2 {
  i8(signed char),
  i32(int),
};

// DUMP-LABEL: CXXRecordDecl {{.*}} choice C3 definition
// DUMP: ChoiceAlternativeDecl {{.*}} none index 0 default
// DUMP-NEXT: ChoiceAlternativeDecl {{.*}} i index 1 'int'
// DUMP-NEXT: ChoiceAlternativeDecl {{.*}} f index 2 'float'
// DUMP: FieldDecl {{.*}} implicit choice.tag 'unsigned char'
// DUMP: CXXRecordDecl {{.*}} implicit union choice.union definition
// DUMP: FieldDecl {{.*}} implicit i 'int'
// DUMP: FieldDecl {{.*}} implicit f 'float'
// DUMP: FieldDecl {{.*}} implicit choice.storage
// PRINT: choice C3 {
// PRINT-NEXT: default none,
// PRINT-NEXT: i(int),
// PRINT-NEXT: f(float);
// PRINT-NEXT: };
choice C3 {
  default none,
  i(int),
  f(float),
};

// Members follow the alternatives after a ';'. The alternatives are
// members of the choice, so its member functions can name them.
// PRINT: choice WithMembers {
// PRINT-NEXT: [[SAFETY_UNWRAP:\[\[safety::unwrap\]\]]] some(int),
// PRINT-NEXT: none;
// PRINT-NEXT: int f(this WithMembers self) safe {
// PRINT: static int count();
// PRINT-NEXT: static constexpr int limit = 3;
// PRINT-NEXT: struct Nested {
choice WithMembers {
  [[safety::unwrap]] some(int),
  none;

  int f(self) safe { return 1; }
  static int count();
  static constexpr int limit = 3;
  struct Nested { int x; };
  using alias = int;
private:
  void helper();
public:
  ~WithMembers() safe;
};

// A forward declaration, and an elaborated type specifier naming a choice.
choice Fwd;
choice Fwd { a, b };
choice Fwd *fwd_ptr;

// An empty choice, and one whose list is ended by ';' alone.
// PRINT: choice Empty {
// PRINT-NEXT: };
// PRINT-NEXT: choice OnlyMembers {
// PRINT-NEXT: ;
// PRINT-NEXT: void f();
// PRINT-NEXT: };
choice Empty { };
choice OnlyMembers { ; void f(); };

// Payloads of reference, pointer, array, const, class and choice type.
struct S { int x; ~S(); };
choice Payloads {
  ref(int &),
  ptr(int *),
  arr(int[3]),
  cst(const int),
  cstarr(const int[2]),
  cls(S),
  nested(C2),
};

// A choice in a function and in a class.
void local() {
  choice Local { a, b(int) };
}
struct Outer {
  choice Inner { x, y };
};

// Choice templates; a choice can't be partially specialized here, but a
// template's payloads may depend on its parameters.
// DUMP-LABEL: ClassTemplateDecl {{.*}} Optional
// DUMP: CXXRecordDecl {{.*}} choice Optional definition
// DUMP: ChoiceAlternativeDecl {{.*}} none index 0 default
// DUMP-NEXT: ChoiceAlternativeDecl {{.*}} some index 1 'T'
// DUMP: ClassTemplateSpecializationDecl {{.*}} choice Optional definition
// DUMP: ChoiceAlternativeDecl {{.*}} none index 0 default
// DUMP-NEXT: ChoiceAlternativeDecl {{.*}} some index 1 'int'
// DUMP: FieldDecl {{.*}} implicit choice.tag 'unsigned char'
// DUMP: FieldDecl {{.*}} implicit some 'int'
// PRINT: template <typename T> choice Optional {
// PRINT-NEXT: default none,
// PRINT-NEXT: [[SAFETY_UNWRAP]] some(T);
// PRINT-NEXT: T unwrap(this Optional<T> self) safe;
template<typename T>
choice Optional {
  default none,
  [[safety::unwrap]] some(T);

  T unwrap(self) safe;
};
Optional<int> *opt_int;
static_assert(sizeof(Optional<int>) == 8);

template<typename T, typename E>
choice Expected {
  ok(T),
  err(E);
};
static_assert(sizeof(Expected<char, double>) == 16);

// Outside the feature again, 'choice' is an identifier.
#feature off safety
int choice2 = choice;
