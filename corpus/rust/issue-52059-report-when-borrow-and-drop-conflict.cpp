// Returning the mutable borrow held by a by-value parameter whose type has a
// destructor is rejected, whether it is copied (reborrowed) or moved out.
//
// Translated from rust-lang/rust tests/ui/nll/issue-52059-report-when-borrow-and-drop-conflict.rs
// (MIT/Apache-2.0, see third_party/corpus/README.md). Each Rust
// "//~ ERROR" marker becomes an expected error diagnostic.
//
// REQUIRES: safecxx-borrowck, safecxx-lifetime, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

struct S/(a) {
  std2::string^/a url;
  ~S() safe { }
};

// s's destructor may still use the borrow that is returned.
std2::string^ finish_1(S s) safe {
  return s.url; // expected-error {{cannot drop 's' while it is mutably borrowed}} \
                // expected-note {{mutable borrow of '*s.url' created here}} \
                // expected-note {{borrow later used here, through 's'}}
}

std2::string^ finish_2(S s) safe {
  std2::string^ p = ^*s.url; return p; // expected-error {{cannot drop 's' while it is mutably borrowed}} \
                                       // expected-note {{mutable borrow of '*s.url' created here}} \
                                       // expected-note {{borrow later used here, through 's'}}
}

std2::string^ finish_3(S s) safe {
  std2::string^ p = s.url; return p; // expected-error {{cannot drop 's' while it is mutably borrowed}} \
                                     // expected-note {{mutable borrow of '*s.url' created here}} \
                                     // expected-note {{borrow later used here, through 's'}}
}

std2::string^ finish_4(S s) safe {
  std2::string^ p = rel s.url; return p; // expected-error {{cannot relocate a subobject of 'S', which has a user-provided destructor}}
}

int main() safe {}
