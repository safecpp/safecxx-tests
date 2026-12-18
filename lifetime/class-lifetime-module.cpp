// The lifetime-parameter-list of a class is stored in a module with the
// class: an importer names the class with lifetime arguments, and its
// outlives-constraints hold, as when the class is declared in the same file
// (class-lifetime-pch.cpp has the same checks through a precompiled header).
// REQUIRES: safecxx
// RUN: rm -rf %t && mkdir -p %t
// RUN: %safecxx -std=c++20 --precompile %S/Inputs/classes.cppm -o %t/classes.pcm
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify -fmodule-file=classes=%t/classes.pcm %s

import classes;
#feature on safety

// The class takes a lifetime argument.
auto first/(a)(view/a v) safe -> const int^/a { return v.p; }

// 'a : b' is known: what lives for a lives for b.
auto longer_as_shorter/(a, b)(two/a/b t) safe -> const int^/b { return t.p; }
auto shorter_as_longer/(a, b)(two/a/b t) safe -> const int^/a { // expected-note {{declare it with the outlives-constraint 'b : a'}}
  return t.q; // expected-error {{lifetime may not live long enough: /b must outlive /a}}
}

// An object of the class holds its borrow.
int dangling() safe {
  const int^ keep;
  {
    int x = 1;
    view v{^const x}; // expected-note {{shared borrow of 'x' created here}}
    keep = pick(v);
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here}}
}

int through_template() safe {
  const int^ keep;
  {
    int x = 1;
    holder<int> h{^const x}; // expected-note {{shared borrow of 'x' created here}}
    keep = h.get();
  } // expected-error {{'x' goes out of scope while it is still borrowed}}
  return *keep; // expected-note {{borrow later used here}}
}
