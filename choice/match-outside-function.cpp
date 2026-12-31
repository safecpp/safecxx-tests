// 'return?' is a statement in disguise, so it is rejected where there is no
// function to return from.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -ferror-limit=0 -Xclang -verify %s

#feature on safety
#include <std2.h>

std2::optional<int> maybe() safe;

int unwrapped = return? maybe(); // expected-error {{'return?' can be used only inside a function}}
