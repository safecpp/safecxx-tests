// An operator of an interface is named in the messages about its impls.
//
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety

interface adds {
  int operator+(const self^, int) safe; // expected-note {{'adds::operator+' declared here}}
};
impl int : adds {}; // expected-error {{'impl<int, adds>' does not implement 'adds::operator+'}}
