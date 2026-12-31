// Assigning a class that relocates replaces the object's bytes, its vtable
// pointers included. Through a borrow the object may be the base of a derived
// one, which would be left with the vtable of the base, so it is unsafe for a
// class that has virtual functions and is not final.
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct Base { virtual ~Base() safe { } int a = 1; };
struct Final final : Base { ~Final() safe { } };
struct Plain { ~Plain() safe { } int a = 1; };
struct Holder { Base b; Base^ borrowed(self^) safe { return ^self->b; } };

void through_borrow(Base^ b) safe {
  *b = Base{}; // expected-error {{replacing an object that may be the base of another, of a class that has virtual functions and is not 'final', is unsafe in a safe context}} \
               // expected-note {{'unsafe' block}}
}
void returned(Holder^ h, std2::vector<Base>^ v) safe {
  *mut h->borrowed() = Base{}; // expected-error {{replacing an object}} expected-note {{'unsafe' block}}
  // No unsafe-block is offered here: the range of a subscript 'v[0]' begins
  // at its ']', which is not where the statement is written to begin.
  mut v[0] = Base{};           // expected-error {{replacing an object}}
}
void library(Base^ x, Base^ y) safe {
  std2::swap(x, y);                // expected-error {{calling 'swap<Base>', which is not 'safe'}} expected-note {{'unsafe' block}}
  auto a = std2::replace(x, Base{});  // expected-error {{calling 'replace<Base>', which is not 'safe'}} expected-note {{'unsafe' block}}
  auto b = std2::exchange(x, Base{}); // expected-error {{calling 'exchange<Base>', which is not 'safe'}} expected-note {{'unsafe' block}}
}
template<typename T> void generic(T^ t, T v) safe { *t = rel v; } // expected-error {{replacing an object}} expected-note {{'unsafe' block}}
template void generic<Plain>(Plain^, Plain) safe;
template void generic<Final>(Final^, Final) safe;
template void generic<Base>(Base^, Base) safe; // expected-note {{in instantiation of function template specialization 'generic<Base>' requested here}}

// Accepted: a variable, member or array element is a complete object, and so
// is one of a final class or of a class without virtual functions, or whose
// base part has no vtable pointer to lose.
void accepted(Holder^ h, Final^ f, Final^ g, Plain^ p, Plain^ q, [Base; dyn]^ s,
              [Base; 2]^ array) safe {
  Base local{};
  local = Base{};
  h->b = Base{};
  (*array)[0] = Base{};
  s[0] = Base{};
  *f = Final{};
  *p = Plain{};
  std2::swap(f, g);
  std2::swap(p, q);
  auto a = std2::replace(f, Final{});
}
void in_unsafe(Base^ b) safe { unsafe { *b = Base{}; } }
void not_safe(Base^ x, Base^ y) { std2::swap(x, y); }
