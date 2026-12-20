// The #feature directive and the __SAFE_CXX__ macro, independent of what
// the safety feature does.
// REQUIRES: safecxx
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s
// RUN: not %safecxx -fsyntax-only -x c %s 2>&1 | FileCheck --check-prefix=CMODE %s

// CMODE: invalid preprocessing directive

#feature on safety
#feature off safety
#feature on safety
#feature on bogus           // expected-error {{unknown feature 'bogus'}}
#feature on safety bogus2   // expected-error {{unknown feature 'bogus2'}}
#feature                    // expected-error {{expected 'on' or 'off' after '#feature'}}
#feature sideways safety    // expected-error {{expected 'on' or 'off' after '#feature'}}
#feature on                 // expected-error {{expected a feature name}}
#feature on 42              // expected-error {{expected a feature name}}

#if 0
#feature this is skipped and not checked
#endif

#ifndef __SAFE_CXX__
#error "__SAFE_CXX__ is not defined"
#endif
static_assert(__SAFE_CXX__ == 1, "");
