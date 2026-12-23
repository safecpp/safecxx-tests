// A type trait in a function template's return type keeps the lifetimes of the
// template argument it is applied to. libc++ declares std::declval this way,
// and std::move and std::forward.
// REQUIRES: safecxx-borrowck
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

template <class T> using add_rvalue_t = __add_rvalue_reference(T);
template <class T> add_rvalue_t<T> by_alias() noexcept;
template <class T> __add_rvalue_reference(T) by_trait() noexcept;
template <class T> __decay(T) decayed() noexcept;
template <class T> __remove_reference_t(T)&& move_(T&& t) noexcept {
  return static_cast<__remove_reference_t(T)&&>(t);
}

#feature on safety

struct view/(a) { const int^/a p; };

template <class T> struct uses {
  using A = decltype(by_alias<T>());
  using B = decltype(by_trait<T>());
  using C = decltype(decayed<T>());
};
uses<view> v;
uses<const int^> b;
uses<view^> bv;
uses<int> i;

// The result of move_ is tied to its argument's lifetime.
int moved() safe {
  int n = 1;
  const int^ r = ^const n; // expected-note {{borrow of 'n' created here}}
  const int^ s;
  unsafe { s = move_(r); }
  n = 2; // expected-error {{cannot write to 'n' while it is borrowed}}
  return *s; // expected-note {{later used here}}
}
