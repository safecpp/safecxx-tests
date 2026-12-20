// Double free: a heap object is destroyed twice.
//
// Translated from the NIST Juliet C/C++ 1.3 test case
// CWE415_Double_Free/s02/CWE415_Double_Free__new_delete_int64_t_01.cpp
// (see third_party/corpus/README.md). new/delete becomes std2::box and drp;
// the uninitialized new becomes box::make_default(). The Juliet bad() must
// be rejected; goodG2B() and goodB2G() must compile.
//
// REQUIRES: safecxx-borrowck, safecxx-rel, safecxx-std2
// RUN: %safecxx -std=c++20 -fsyntax-only -Xclang -verify %s

#feature on safety
#include <std2.h>

void bad() safe {
  std2::box<int64_t> data = std2::box<int64_t>::make_default();
  drp data; // expected-note {{'data' dropped here}}
  drp data; // expected-error {{cannot use 'data' of type 'std2::box<int64_t>' (aka 'std2::box<long>') after it was dropped}}
}

// Good source, bad sink: the object is destroyed once, by the sink.
void goodG2B() safe {
  std2::box<int64_t> data = std2::box<int64_t>::make_default();
  drp data;
}

// Bad source, good sink: the source destroys the object and the sink does
// not destroy it again.
void goodB2G() safe {
  std2::box<int64_t> data = std2::box<int64_t>::make_default();
  drp data;
}
