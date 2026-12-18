// Circle's compile-time string formatting, as std2.h uses it
// ('panic("{} is none".format(optional~string))'): 'T~string' is the name
// of type T and '"fmt".format(args...)' replaces each '{}' ('{N}') with the
// next (Nth) argument, a string literal or an integral constant. Both are
// string literals, so they convert to std2::string_constant. In a template
// they wait for their operands.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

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

namespace ns {
template<class T, class U> struct pair {};
} // namespace ns
template<class T> struct box {};
using P = const int *;
enum E { e3 = 3 };

constexpr bool eq(const char *a, const char *b) {
  while (*a && *a == *b) {
    ++a;
    ++b;
  }
  return *a == *b;
}

// Type names are printed canonical, with their scopes.
static_assert(eq(int~string, "int"));
static_assert(eq(box<ns::pair<int, unsigned long>>~string,
                 "box<ns::pair<int, unsigned long>>"));
static_assert(eq(P~string, "const int *"));
static_assert(eq(E~string, "E"));
static_assert(sizeof(int~string) == 4);

// Arguments: string literals as they are, integers in decimal (a character
// is its code, as in Circle), bool as 'true'/'false'.
static_assert(eq("a{}b{}c".format(1, 'x'), "a1b120c"));
static_assert(eq("[{}]".format(-12), "[-12]"));
static_assert(eq("[{}]".format(4000000000u), "[4000000000]"));
static_assert(eq("[{}]".format(true), "[true]"));
static_assert(eq("{}".format(e3), "3"));
static_assert(eq("{{}}[{}]".format(1), "{}[1]"));
static_assert(eq("[{}][{}]".format(int~string, 2 + 3), "[int][5]"));
static_assert(eq("{1}{0}{1}".format("a", "b"), "bab"));
static_assert(eq("no fields".format(), "no fields"));
static_assert(eq("extra {}".format(1, 2), "extra 1"));
static_assert(sizeof("{}".format(12345)) == 6);
constexpr int seven = 7;
static_assert(eq("n={}".format(seven), "n=7"));

// In templates.
template<class T> constexpr const char *name() { return T~string; }
static_assert(eq(name<box<int>>(), "box<int>"));

template<class T> struct holder {
  static constexpr const char *msg() { return "{} is held".format(holder~string); }
};
static_assert(eq(holder<char>::msg(), "holder<char> is held"));

template<int N> constexpr const char *num() { return "n={}".format(N); }
static_assert(eq(num<42>(), "n=42"));

template<class... Ts> constexpr const char *names() {
  return "{}|{}".format(Ts~string...);
}
static_assert(eq(names<int, char>(), "int|char"));

// The result is a string literal, so it converts to std2::string_constant.
void take(std2::string_constant<char>) safe;
void use() safe {
  take("{} is err".format(box<int>~string));
  take(int~string);
}

void errors() {
  int n = 1; // expected-note {{declared here}}
  (void)"{}".format(n); // expected-error {{expression is not an integral constant expression}} \
                        // expected-note {{read of non-const variable 'n' is not allowed in a constant expression}}
  (void)"{}".format(1.5); // expected-error {{cannot format an argument of type 'double'}}
  (void)"{}".format(P()); // expected-error {{cannot format an argument of type 'P' (aka 'const int *')}}
  (void)"{} {}".format(1); // expected-error {{format string refers to argument 1, but only 1 argument was given}}
  (void)"{}".format(); // expected-error {{format string refers to argument 0, but no arguments were given}}
  (void)"x{".format(1); // expected-error {{unmatched '{' in format string}}
  (void)"x}".format(1); // expected-error {{unmatched '}' in format string}}
  (void)"{:x}".format(1); // expected-error {{unsupported replacement field '{:x}' in format string; only '{}' and '{N}' are supported}}
  (void)L"{}".format(1); // expected-error {{'.format' requires an ordinary or UTF-8 string literal}}
}

template<int N> const char *bad() {
  return "{} {}".format(N); // expected-error {{format string refers to argument 1, but only 1 argument was given}}
}
template const char *bad<1>(); // expected-note {{in instantiation of function template specialization 'bad<1>' requested here}}

#feature off safety

// Without safety a string literal has no members.
const char *legacy = "{}".format(1); // expected-error {{member reference base type 'const char[3]' is not a structure or union}}
