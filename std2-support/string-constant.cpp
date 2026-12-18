// A string literal converts to std2::string_constant<C> (C its character
// type) by a standard conversion of Exact Match rank, without a constructor,
// as in Circle 226. Where safety is on, that conversion beats any other
// conversion of the literal in overload resolution; elsewhere it ties with
// them. Template arguments aren't deduced from it.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -std=c++20 -fsyntax-only -Xclang -ast-dump %s 2>/dev/null | FileCheck %s

#feature on safety

namespace std2 {
template<class CharT>
class string_constant {
  const [CharT; dyn]^/static _text;
  string_constant() = delete;

public:
  const [CharT; dyn]^/static text(self) noexcept safe { return self._text; }
};
} // namespace std2

// A class named string_constant elsewhere gets no conversion.
namespace other {
template<class CharT>
class string_constant { // expected-note 2+ {{candidate constructor}}
  const [CharT; dyn]^/static _text;
};
} // namespace other

struct A {};
struct B {};

void take(std2::string_constant<char>) safe; // #take
void take8(std2::string_constant<char8_t>) safe; // #take8
void take_ref(const std2::string_constant<char>&) safe;

template<class C>
struct View {
  View(std2::string_constant<C>) safe;
};

void conversions() safe {
  take("hello");
  take(("paren"));
  take("con" "cat");
  take8(u8"utf8");
  take_ref("by reference");
  std2::string_constant<char> a = "copy";
  std2::string_constant<char> b("direct");
  const std2::string_constant<char> c = "const";
  View<char> v = "through a converting constructor";
  (void)a;
  (void)b;
  (void)c;
  (void)v;
}

// CHECK-LABEL: FunctionDecl {{.*}} conversions
// CHECK: ImplicitCastExpr {{.*}} 'std2::string_constant<char>' <SafeCxxStringConstant>
// CHECK-NEXT: StringLiteral {{.*}} "hello"

std2::string_constant<char> ret() safe { return "returned"; }
View<char> ret_view() safe { return "returned view"; }

void mismatches() {
  take(u8"x");          // expected-error {{no matching function for call to 'take'}}
  take8("x");           // expected-error {{no matching function for call to 'take8'}}
  const char *p = "x";
  take(p);              // expected-error {{no matching function for call to 'take'}}
  other::string_constant<char> o = "x"; // expected-error {{no viable conversion}}
}
// expected-note@#take 2 {{candidate function not viable}}
// expected-note@#take8 {{candidate function not viable}}

template<class C> void deduce(std2::string_constant<C>) safe; // expected-note {{candidate template ignored}}
void no_deduction() safe {
  deduce("x"); // expected-error {{no matching function for call to 'deduce'}}
  deduce<char>("x");
}

// Where safety is on, the string-constant conversion wins.
A pick(const char *);
B pick(std2::string_constant<char>);
static_assert(__is_same(decltype(pick("x")), B));

A pick_ref(const char (&)[2]);
B pick_ref(std2::string_constant<char>);
static_assert(__is_same(decltype(pick_ref("x")), B));

struct FromPtr { FromPtr(const char *); };
A pick_udc(FromPtr);
B pick_udc(std2::string_constant<char>);
static_assert(__is_same(decltype(pick_udc("x")), B));

// A literal of another character type converts as before.
A pick8(const char8_t *);
B pick8(std2::string_constant<char>);
static_assert(__is_same(decltype(pick8(u8"x")), A));

#feature off safety

// Elsewhere the conversions are indistinguishable.
A legacy(const char *);              // expected-note {{candidate function}}
B legacy(std2::string_constant<char>); // expected-note {{candidate function}}
void legacy_call() {
  legacy("x"); // expected-error {{call to 'legacy' is ambiguous}}
  take("legacy code converts too");
}
