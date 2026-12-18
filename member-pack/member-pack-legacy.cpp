// Without '#feature on safety', a member pack is the standard error.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

template<typename... Ts>
struct S {
  Ts... m; // expected-error {{only function and template parameters can be parameter packs}} \
           // expected-error {{data member type contains unexpanded parameter pack 'Ts'}}
};
