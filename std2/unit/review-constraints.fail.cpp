// Uses that std2 refuses because they would copy a mutable borrow, take apart
// or free an object of an unknown class, make a value that breaks what the
// library relies on, or run a move constructor that isn't safe. Only the
// errors are checked; the notes name lines of the headers.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify -Xclang -verify-ignore-unexpected=note %s

#feature on safety
#include <std2.h>

using std2::box;
using std2::vector;

// The bytes of these could be copied, but each holds a mutable borrow.
struct holds/(a) { int^/a p; };
void copies(vector<holds>^ a, vector<holds>^ b, vector<(int^, int)>^ c, vector<(int^, int)>^ d) safe {
  std2::copy(a.slice(), b.slice()); // expected-error {{no matching function for call to 'copy'}}
  std2::copy(c.slice(), d.slice()); // expected-error {{no matching function for call to 'copy'}}
}

// A box of a class that others derive from may own an object of one of those.
interface shape { int area(const self^) safe; };
struct base { virtual ~base() safe {} };
struct derived final : base { int x; };
impl base : shape { int area(const self^) safe override { return 1; } };
impl derived : shape { int area(const self^) safe override { return 2; } };
void unknown_object(box<base> b, box<derived> d) safe {
  box<dyn shape> known(rel d);
  box<dyn shape> by_value{base{}};
  box<dyn shape> bad(rel b); // expected-error {{no matching constructor for initialization of 'box<dyn shape>'}}
}

// Its storage doesn't come from the global operator new.
struct pooled {
  int x;
  static void* operator new(std::size_t n, const std::nothrow_t&) noexcept;
  static void* operator new(std::size_t n);
  static void operator delete(void* p);
  static void operator delete(void* p, std::align_val_t);
};
void own_storage(box<pooled> b) {
  pooled p = (rel b).into_inner(); // expected-error {{invalid reference to function 'into_inner': constraints not satisfied}}
}

void null_names() safe {
  std2::source_location loc{}; // expected-error {{calling a private constructor of class 'std2::source_location'}}
}

// NaN has no place among the keys.
void float_keys() safe {
  std2::map<double, int> m{}; // expected-error@*:* {{static assertion failed due to requirement '!std::is_floating_point_v<double> || !__is_same(std2::less<double>, std2::less<double>)'}}
  std2::set<float> s{}; // expected-error@*:* {{static assertion failed due to requirement '!std::is_floating_point_v<float> || !__is_same(std2::less<float>, std2::less<float>)'}}
}

struct moves_unsafely {
  int x;
  moves_unsafely(moves_unsafely&& o);
  ~moves_unsafely() safe {}
};
void move_constructor(std::vector<moves_unsafely>^ v) safe {
  auto w = std2::from_std(v); // expected-error {{calling 'from_std<moves_unsafely>', which is not 'safe', is unsafe in a safe context}}
}

// All of the literal is checked, a null character in it included.
void after_null() safe {
  std2::string s = std2::format("{}\0{} {:d}", 1); // expected-error {{call to consteval function}}
}
