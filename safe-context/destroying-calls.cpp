// A template that destroys objects of a type chosen by its caller. Whether
// that is safe depends on the type's destructor, so the call is an error in
// safe code when the destructor is not safe, however deep in the template and
// its unsafe-blocks the object is destroyed.
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety
#include <std2.h>
#include <string>

struct M { int n = 0; M() safe; ~M(); int get() const safe; }; // expected-note 1+ {{'~M' is declared here without 'safe'}}
struct Ok { int n = 0; ~Ok() safe { } };

void vector(std2::vector<M>^ v) safe {
  mut v.clear();     // expected-error {{calling 'clear' is unsafe in a safe context, because it may destroy an object and so call '~M', which is not 'safe'}} expected-note {{'unsafe' block}}
  mut v.truncate(1); // expected-error {{calling 'truncate' is unsafe}} expected-note {{'unsafe' block}}
  mut v.erase(0, 1); // expected-error {{calling 'erase' is unsafe}} expected-note {{'unsafe' block}}
}
void others(std2::deque<M>^ d, std2::map<int, M>^ m, std2::unordered_map<int, M>^ u,
            std2::vector<std2::box<M>>^ b, std2::vector<std::string>^ s) safe {
  mut d.clear(); // expected-error {{so call '~M'}} expected-note {{'unsafe' block}}
  mut m.clear(); // expected-error {{so call '~M'}} expected-note {{'unsafe' block}}
  mut u.clear(); // expected-error {{so call '~M'}} expected-note {{'unsafe' block}}
  mut b.clear(); // expected-error {{so call '~M'}} expected-note {{'unsafe' block}}
}

// Assignment destroys the old object.
void assign(std2::optional<M>^ o) safe {
  *o = .none; // expected-error {{destroying 'std2::optional<M>' is unsafe in a safe context, because it calls '~M'}} expected-note {{'unsafe' block}}
}

// A user's template, through another one.
template<typename T> void wipe(std2::vector<T>^ v) safe { mut v.clear(); }
template<typename T> void wipe_all(T^ v) safe { wipe(v); }
template<typename T> void look(std2::vector<T>^ v) safe { (void)v.size(); }
template<typename T> void destroy(T^ t) safe { unsafe { (*t).~T(); } }
template<typename T> void undefined(T^ t) safe;
template<typename T> void destroy_first([T; dyn]^ s) safe { unsafe { s[0].~T(); } }
struct Holder { std2::vector<M> v; };
void templates(std2::vector<M>^ v, M^ m, Holder^ h) safe {
  wipe(v);        // expected-error {{calling 'wipe<M>' is unsafe}} expected-note {{'unsafe' block}}
  wipe_all(v);    // expected-error {{calling 'wipe_all<std2::vector<M>>' is unsafe}} expected-note {{'unsafe' block}}
  destroy(m);     // expected-error {{calling 'destroy<M>' is unsafe}} expected-note {{'unsafe' block}}
  undefined(m);   // expected-error {{calling 'undefined<M>' is unsafe}} expected-note {{'unsafe' block}}
  mut h->v.clear(); // expected-error {{calling 'clear' is unsafe}} expected-note {{'unsafe' block}}
  look(v);
  destroy_first<M>(mut v.slice()); // expected-error {{calling 'destroy_first<M>' is unsafe}} expected-note {{'unsafe' block}}
}

// Reading and changing the elements in place is accepted, as is everything
// for a type whose destructor is safe or that is unsafe-qualified.
int elements(std2::vector<M>^ v, std2::map<int, M>^ m) safe {
  mut v[0].n = 1;
  for (M^ e : mut v.iter()) e->n += 1;
  mut v.reserve(10);
  return (int)v.size() + v[0].get() + m[1].n;
}
void accepted(std2::vector<Ok>^ v, std2::vector<unsafe M>^ u, std2::map<int, std2::string>^ m) safe {
  mut v.clear(); mut u.clear(); mut m.clear();
  wipe(v); destroy(^mut v[0]);
}
void in_unsafe(std2::vector<M>^ v) safe { unsafe { mut v.clear(); } }
void not_safe(std2::vector<M>^ v) { mut v.clear(); wipe(v); }

// The objects are also found through a borrow that a member of an argument
// holds, as an iterator does.
template<typename T> struct Cursor/(a) { T^/a p; };
template<typename T> struct Nested/(a) { Cursor<T>/a c; };
template<typename T> struct Reader/(a) { const T^/a p; };
template<typename T> void end_cursor(Cursor<T> c) safe { unsafe { (*c.p).~T(); } }
template<typename T> void end_through(Cursor<T>^ c) safe { unsafe { (*c->p).~T(); } }
template<typename T> void end_nested(Nested<T> n) safe { unsafe { (*n.c.p).~T(); } }
template<typename T> int read_cursor(Cursor<T> c) safe { return 1; }
void inside(M^ m, Ok^ k) safe {
  end_cursor(Cursor<M>{^*m}); // expected-error {{calling 'end_cursor<M>' is unsafe}} expected-note {{'unsafe' block}}
  Cursor<M> c{^*m};
  end_through(^c); // expected-error {{calling 'end_through<M>' is unsafe}} expected-note {{'unsafe' block}}
  end_nested(Nested<M>{Cursor<M>{^*m}}); // expected-error {{calling 'end_nested<M>' is unsafe}} expected-note {{'unsafe' block}}
  read_cursor(Cursor<M>{^*m});
  end_cursor(Cursor<Ok>{^*k});
}

// A const borrow is trusted: destroying what it refers to takes a const_cast
// in the template's unsafe-block, whose author answers for it. This records
// that the call is accepted.
template<typename T> void through_const(const T^ t) safe { unsafe { const_cast<T&>(*addr *t).~T(); } }
void const_borrow(const M^ m) safe { through_const(m); }
